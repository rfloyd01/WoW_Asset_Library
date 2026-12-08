#include "wow/exporters/ObjWriter.h"

#include <cmath>
#include <fstream>
#include <iomanip>
#include <limits>
#include <locale>
#include <sstream>
#include <string>
#include <algorithm>
#include <optional>
#include <span>
#include <string_view>
#include <unordered_set>
#include <utility>
#include <vector>

#include "wow/core/Error.h"

namespace wow::exporters
{
    namespace
    {
        math::Vector3 convertVector(
            const math::Vector3& value,
            ObjCoordinateSystem coordinateSystem)
        {
            switch (coordinateSystem)
            {
            case ObjCoordinateSystem::Native:
                return value;

            case ObjCoordinateSystem::YUp:
                return {
                    value.x,
                    value.z,
                    -value.y
                };
            }

            return value;
        }

        math::Vector2 convertUV(
            const math::Vector2& value,
            bool flipV)
        {
            return {
                value.x,
                flipV ? 1.0f - value.y : value.y
            };
        }

        bool isFinite(const math::Vector3& value)
        {
            return std::isfinite(value.x) &&
                std::isfinite(value.y) &&
                std::isfinite(value.z);
        }

        bool isFinite(const math::Vector2& value)
        {
            return std::isfinite(value.x) &&
                std::isfinite(value.y);
        }

        core::Result<void> validateExport(
            const assets::StaticMesh& mesh,
            const ObjWriteOptions& options)
        {
            if (options.uvChannel >=
                assets::MeshTextureCoordinateCount)
            {
                return core::Result<void>::failure({
                    core::ErrorCode::InvalidArgument,
                    "Invalid OBJ texture coordinate channel.",
                    std::nullopt
                    });
            }

            switch (options.coordinateSystem)
            {
            case ObjCoordinateSystem::Native:
            case ObjCoordinateSystem::YUp:
                break;

            default:
                return core::Result<void>::failure({
                    core::ErrorCode::InvalidArgument,
                    "Invalid OBJ coordinate system.",
                    std::nullopt
                    });
            }

            const auto vertices = mesh.vertices();

            for (std::size_t i = 0;
                i < vertices.size();
                ++i)
            {
                const auto& vertex = vertices[i];

                const auto uv = convertUV(
                    vertex.textureCoordinates[
                        options.uvChannel],
                        options.flipV);

                if (!isFinite(vertex.position) ||
                    !isFinite(vertex.normal) ||
                    !isFinite(uv))
                {
                    return core::Result<void>::failure({
                        core::ErrorCode::InvalidData,
                        "OBJ vertex " +
                            std::to_string(i) +
                            " contains non-finite attributes.",
                        std::nullopt
                        });
                }
            }

            return core::Result<void>::success();
        }

        struct ObjFaceGroup
        {
            std::size_t sectionIndex = 0;

            std::size_t firstIndex = 0;
            std::size_t indexCount = 0;

            std::size_t materialIndex = 0;
        };

        bool isSafeObjToken(
            std::string_view value) noexcept
        {
            if (value.empty())
            {
                return false;
            }

            for (const unsigned char character : value)
            {
                const bool isLetter =
                    (character >= 'a' &&
                        character <= 'z') ||
                    (character >= 'A' &&
                        character <= 'Z');

                const bool isDigit =
                    character >= '0' &&
                    character <= '9';

                if (!isLetter &&
                    !isDigit &&
                    character != '_' &&
                    character != '-' &&
                    character != '.')
                {
                    return false;
                }
            }

            return true;
        }

        bool isSafeMaterialLibrary(
            std::string_view value) noexcept
        {
            if (!isSafeObjToken(value))
            {
                return false;
            }

            return value != "." &&
                value != "..";
        }

        core::Result<std::vector<ObjFaceGroup>>
            validateModelExport(
                const assets::ModelAsset& model,
                const ObjMaterialMapping& mapping,
                std::string_view materialLibrary,
                const ObjWriteOptions& options)
        {
            using ValidationResult =
                core::Result<std::vector<ObjFaceGroup>>;

            const auto geometryValidation =
                validateExport(
                    model.mesh(),
                    options);

            if (!geometryValidation)
            {
                return ValidationResult::failure(
                    geometryValidation.error());
            }

            if (options.uvChannel != 0)
            {
                return ValidationResult::failure({
                    core::ErrorCode::InvalidArgument,
                    "Material-aware OBJ export requires UV0.",
                    std::nullopt
                    });
            }

            if (!isSafeMaterialLibrary(materialLibrary))
            {
                return ValidationResult::failure({
                    core::ErrorCode::InvalidArgument,
                    "Invalid OBJ material library filename.",
                    std::nullopt
                    });
            }

            const auto sections = model.sections();

            if (mapping.sectionAssignmentCount() !=
                sections.size())
            {
                return ValidationResult::failure({
                    core::ErrorCode::InvalidData,
                    "OBJ section assignment count mismatch.",
                    std::nullopt
                    });
            }

            // Validate material definitions.

            std::unordered_set<std::string>
                materialNames;

            materialNames.reserve(
                mapping.materialCount());

            for (std::size_t i = 0;
                i < mapping.materialCount();
                ++i)
            {
                const auto& material =
                    mapping.materials[i];

                if (!isSafeObjToken(material.name))
                {
                    return ValidationResult::failure({
                        core::ErrorCode::InvalidData,
                        "Invalid OBJ material name at index " +
                            std::to_string(i),
                        std::nullopt
                        });
                }

                if (!materialNames.insert(
                    material.name).second)
                {
                    return ValidationResult::failure({
                        core::ErrorCode::InvalidData,
                        "Duplicate OBJ material name: " +
                            material.name,
                        std::nullopt
                        });
                }

                if (material.diffuseTextureIndex >=
                    mapping.textureCount())
                {
                    return ValidationResult::failure({
                        core::ErrorCode::OutOfBounds,
                        "Invalid texture reference in OBJ material " +
                            std::to_string(i),
                        std::nullopt
                        });
                }

                if (material.coordinates.source !=
                    assets::TextureCoordinateSource::UV0)
                {
                    return ValidationResult::failure({
                        core::ErrorCode::UnsupportedFormat,
                        "OBJ material requires unsupported "
                        "texture coordinates.",
                        std::nullopt
                        });
                }
            }

            // Validate section assignments.

            std::vector<bool> assignedSections(
                sections.size(),
                false);

            std::vector<ObjFaceGroup> groups;

            groups.reserve(sections.size());

            for (const auto& assignment :
                mapping.sectionAssignments)
            {
                const auto sectionIndex =
                    assignment.sectionIndex;

                if (sectionIndex >= sections.size())
                {
                    return ValidationResult::failure({
                        core::ErrorCode::OutOfBounds,
                        "Invalid OBJ section reference.",
                        std::nullopt
                        });
                }

                if (assignment.materialIndex >=
                    mapping.materialCount())
                {
                    return ValidationResult::failure({
                        core::ErrorCode::OutOfBounds,
                        "Invalid OBJ material reference.",
                        std::nullopt
                        });
                }

                if (assignedSections[sectionIndex])
                {
                    return ValidationResult::failure({
                        core::ErrorCode::InvalidData,
                        "Duplicate OBJ section assignment: " +
                            std::to_string(sectionIndex),
                        std::nullopt
                        });
                }

                const auto& section =
                    sections[sectionIndex];

                if (section.empty())
                {
                    return ValidationResult::failure({
                        core::ErrorCode::UnsupportedFormat,
                        "Empty OBJ mesh section.",
                        std::nullopt
                        });
                }

                if (!section.isTriangleAligned())
                {
                    return ValidationResult::failure({
                        core::ErrorCode::InvalidData,
                        "OBJ section is not triangle aligned.",
                        std::nullopt
                        });
                }

                if (!section.isWithin(model.indexCount()))
                {
                    return ValidationResult::failure({
                        core::ErrorCode::OutOfBounds,
                        "OBJ section exceeds index buffer.",
                        std::nullopt
                        });
                }

                assignedSections[sectionIndex] = true;

                groups.push_back({
                    sectionIndex,
                    section.firstIndex,
                    section.indexCount,
                    assignment.materialIndex
                    });
            }

            // Preserve original index buffer ordering.

            std::sort(
                groups.begin(),
                groups.end(),

                [](const ObjFaceGroup& lhs,
                    const ObjFaceGroup& rhs)
                {
                    return lhs.firstIndex <
                        rhs.firstIndex;
                });

            // Verify complete, non-overlapping coverage.

            std::size_t expectedFirstIndex = 0;

            for (const auto& group : groups)
            {
                if (group.firstIndex !=
                    expectedFirstIndex)
                {
                    return ValidationResult::failure({
                        core::ErrorCode::UnsupportedFormat,
                        "OBJ sections contain a gap or overlap.",
                        std::nullopt
                        });
                }

                expectedFirstIndex =
                    group.firstIndex +
                    group.indexCount;
            }

            if (expectedFirstIndex != model.indexCount())
            {
                return ValidationResult::failure({
                    core::ErrorCode::UnsupportedFormat,
                    "OBJ sections do not cover the "
                    "complete index buffer.",
                    std::nullopt
                    });
            }

            return ValidationResult::success(
                std::move(groups));
        }

        void writeFaces(
            std::ostream& buffer,
            std::span<const std::uint32_t> indices)
        {
            for (std::size_t i = 0;
                i < indices.size();
                i += 3)
            {
                buffer << 'f';

                for (std::size_t j = 0; j < 3; ++j)
                {
                    const auto index =
                        static_cast<std::uint64_t>(
                            indices[i + j]) + 1;

                    buffer
                        << ' '
                        << index << '/'
                        << index << '/'
                        << index;
                }

                buffer << '\n';
            }
        }

        core::Result<void> writeValidated(
            std::ostream& output,
            const assets::StaticMesh& mesh,
            const ObjWriteOptions& options,
            const ObjMaterialMapping* mapping = nullptr,
            std::string_view materialLibrary = {},
            std::span<const ObjFaceGroup> groups = {})
        {
            std::ostringstream buffer;

            buffer.imbue(std::locale::classic());

            buffer << std::setprecision(
                std::numeric_limits<float>::max_digits10);

            buffer
                << "# Generated by WoWAssetLibrary\n"
                << "# Vertices: "
                << mesh.vertexCount() << '\n'
                << "# Triangles: "
                << mesh.triangleCount() << "\n\n";

            if (mapping != nullptr)
            {
                buffer
                    << "mtllib "
                    << materialLibrary
                    << "\n\n";
            }

            buffer << "o WoWMesh\n\n";

            // Vertex positions

            for (const auto& vertex : mesh.vertices())
            {
                const auto position = convertVector(
                    vertex.position,
                    options.coordinateSystem);

                buffer
                    << "v "
                    << position.x << ' '
                    << position.y << ' '
                    << position.z << '\n';
            }

            buffer << '\n';

            // Texture coordinates

            for (const auto& vertex : mesh.vertices())
            {
                const auto uv = convertUV(
                    vertex.textureCoordinates[
                        options.uvChannel],
                        options.flipV);

                buffer
                    << "vt "
                    << uv.x << ' '
                    << uv.y << '\n';
            }

            buffer << '\n';

            // Vertex normals

            for (const auto& vertex : mesh.vertices())
            {
                const auto normal = convertVector(
                    vertex.normal,
                    options.coordinateSystem);

                buffer
                    << "vn "
                    << normal.x << ' '
                    << normal.y << ' '
                    << normal.z << '\n';
            }

            buffer << '\n';

            // Triangle faces

            const auto indices = mesh.indices();

            if (mapping == nullptr)
            {
                writeFaces(buffer, indices);
            }
            else
            {
                for (const auto& group : groups)
                {
                    const auto& material =
                        mapping->materials[
                            group.materialIndex];

                    buffer
                        << "g section_"
                        << group.sectionIndex
                        << '\n';

                    buffer
                        << "usemtl "
                        << material.name
                        << '\n';

                    writeFaces(
                        buffer,
                        indices.subspan(
                            group.firstIndex,
                            group.indexCount));

                    buffer << '\n';
                }
            }

            if (!buffer)
            {
                return core::Result<void>::failure({
                    core::ErrorCode::FileWriteFailed,
                    "Failed to serialize OBJ data.",
                    std::nullopt
                    });
            }

            const auto text = buffer.str();

            if (text.size() >
                static_cast<std::uintmax_t>(
                    std::numeric_limits<
                    std::streamsize>::max()))
            {
                return core::Result<void>::failure({
                    core::ErrorCode::FileWriteFailed,
                    "OBJ data exceeds stream capacity.",
                    std::nullopt
                    });
            }

            output.write(
                text.data(),
                static_cast<std::streamsize>(text.size()));

            if (!output)
            {
                return core::Result<void>::failure({
                    core::ErrorCode::FileWriteFailed,
                    "Failed to write OBJ data.",
                    std::nullopt
                    });
            }

            return core::Result<void>::success();
        }
    }

    core::Result<void> ObjWriter::write(
        std::ostream& output,
        const assets::StaticMesh& mesh,
        const ObjWriteOptions& options)
    {
        const auto validation =
            validateExport(mesh, options);

        if (!validation)
        {
            return validation;
        }

        return writeValidated(
            output, mesh, options);
    }

    core::Result<void> ObjWriter::write(
        const std::filesystem::path& path,
        const assets::StaticMesh& mesh,
        const ObjWriteOptions& options)
    {
        const auto validation =
            validateExport(mesh, options);

        if (!validation)
        {
            return validation;
        }

        std::ofstream output{
            path,
            std::ios::out | std::ios::trunc
        };

        if (!output)
        {
            return core::Result<void>::failure({
                core::ErrorCode::FileOpenFailed,
                "Failed to open OBJ file: " +
                    path.string(),
                std::nullopt
                });
        }

        const auto result =
            writeValidated(output, mesh, options);

        if (!result)
        {
            return result;
        }

        output.close();

        if (!output)
        {
            return core::Result<void>::failure({
                core::ErrorCode::FileWriteFailed,
                "Failed to finalize OBJ file: " +
                    path.string(),
                std::nullopt
                });
        }

        return core::Result<void>::success();
    }

    core::Result<void> ObjWriter::write(
        std::ostream& output,
        const assets::ModelAsset& model,
        const ObjMaterialMapping& mapping,
        const std::string& materialLibrary,
        const ObjWriteOptions& options)
    {
        const auto validation =
            validateModelExport(
                model,
                mapping,
                materialLibrary,
                options);

        if (!validation)
        {
            return core::Result<void>::failure(
                validation.error());
        }

        return writeValidated(
            output,
            model.mesh(),
            options,
            &mapping,
            materialLibrary,
            validation.value());
    }

    core::Result<void> ObjWriter::write(
        const std::filesystem::path& path,
        const assets::ModelAsset& model,
        const ObjMaterialMapping& mapping,
        const std::string& materialLibrary,
        const ObjWriteOptions& options)
    {
        const auto validation =
            validateModelExport(
                model,
                mapping,
                materialLibrary,
                options);

        if (!validation)
        {
            return core::Result<void>::failure(
                validation.error());
        }

        std::ofstream output{
            path,
            std::ios::out | std::ios::trunc
        };

        if (!output)
        {
            return core::Result<void>::failure({
                core::ErrorCode::FileOpenFailed,
                "Failed to open OBJ file: " +
                    path.string(),
                std::nullopt
                });
        }

        const auto result =
            writeValidated(
                output,
                model.mesh(),
                options,
                &mapping,
                materialLibrary,
                validation.value());

        if (!result)
        {
            return result;
        }

        output.close();

        if (!output)
        {
            return core::Result<void>::failure({
                core::ErrorCode::FileWriteFailed,
                "Failed to finalize OBJ file: " +
                    path.string(),
                std::nullopt
                });
        }

        return core::Result<void>::success();
    }
}