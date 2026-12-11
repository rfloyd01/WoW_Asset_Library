#include <utility>

#include "SkinInspector.h"

#include <array>
#include <iomanip>
#include <iostream>
#include <string>
#include <algorithm>
#include <cstdint>
#include <fstream>
#include <locale>
#include <optional>
#include <span>

#include "wow/io/ArrayDescriptor.h"
#include "wow/core/Error.h"
#include "wow/io/BinaryFile.h"
#include "wow/formats/skin/SkinHeader.h"
#include "wow/formats/skin/SkinHeaderParser.h"
#include "wow/formats/skin/SkinTopology.h"
#include "wow/formats/skin/SkinTopologyParser.h"
#include "wow/formats/skin/SkinSubmesh.h"
#include "wow/formats/skin/SkinSubmeshParser.h"
#include "wow/formats/m2/M2ContainerParser.h"
#include "wow/formats/m2/M2HeaderParser.h"
#include "wow/formats/skin/SkinTextureUnit.h"
#include "wow/formats/skin/SkinTextureUnitParser.h"
#include "wow/assembly/M2ShaderResolver.h"
#include "wow/assembly/M2ShaderNames.h"
#include "wow/assembly/M2VertexCoordinateResolver.h"
#include "wow/assets/TextureCoordinateBinding.h"
#include "wow/assembly/M2PixelShaderTraitsResolver.h"
#include "wow/assembly/M2ShaderDependencies.h"

namespace wow::tools
{
    namespace
    {
        using wow::io::ArrayDescriptor;
        using namespace formats::skin;

        void printError(const core::Error& error)
        {
            std::cerr
                << "Error: " << error.message << '\n'
                << "Error code: "
                << static_cast<unsigned int>(error.code)
                << '\n';

            if (error.offset)
            {
                std::cerr
                    << "Offset: "
                    << error.offset.value()
                    << " (0x"
                    << std::hex
                    << error.offset.value()
                    << std::dec
                    << ")\n";
            }
        }

        void printHeaderInfo(
            const SkinHeader& header,
            std::size_t fileSize)
        {
            std::cout
                << "\n========================================\n"
                << "SKIN header\n"
                << "========================================\n\n";

            std::cout
                << "Magic:              "
                << header.magic.toString() << '\n'
                << "File size:          "
                << fileSize << " bytes\n"
                << "Header size:        "
                << header.headerSize() << " bytes\n"
                << "Bone count field:   "
                << header.boneCount << '\n';
        }

        void printArrayDescriptors(
            const SkinHeader& header)
        {
            struct ArrayInfo
            {
                const char* name;
                const ArrayDescriptor& array;
                std::size_t recordSize;
            };

            const std::array arrays{
                ArrayInfo{
                    "Vertex lookup",
                    header.vertexLookup,
                    SkinVertexLookupRecordSize
                },
                ArrayInfo{
                    "Triangle indices",
                    header.triangleIndices,
                    SkinTriangleIndexRecordSize
                },
                ArrayInfo{
                    "Bone indices",
                    header.boneIndices,
                    SkinBoneIndexRecordSize
                },
                ArrayInfo{
                    "Submeshes",
                    header.submeshes,
                    SkinSubmeshRecordSize
                },
                ArrayInfo{
                    "Texture units",
                    header.textureUnits,
                    SkinTextureUnitRecordSize
                },
                ArrayInfo{
                    "Shadow batches",
                    header.shadowBatches,
                    0
                }
            };

            std::cout
                << "\n========================================\n"
                << "SKIN array descriptors\n"
                << "========================================\n\n";

            std::cout
                << std::left
                << std::setw(22) << "Array"
                << std::right
                << std::setw(10) << "Count"
                << std::setw(10) << "Offset"
                << std::setw(10) << "Stride"
                << std::setw(10) << "Bytes"
                << std::setw(10) << "End"
                << '\n';

            std::cout << std::string(72, '-') << '\n';

            for (const auto& info : arrays)
            {
                std::cout
                    << std::left
                    << std::setw(22) << info.name
                    << std::right
                    << std::setw(10) << info.array.count
                    << std::setw(10) << info.array.offset;

                if (info.recordSize == 0)
                {
                    std::cout
                        << std::setw(10) << "Unknown"
                        << std::setw(10) << "-"
                        << std::setw(10) << "-"
                        << '\n';

                    continue;
                }

                const auto sizeResult =
                    info.array.byteSize(info.recordSize);

                if (!sizeResult)
                {
                    std::cout
                        << std::setw(10) << info.recordSize
                        << std::setw(10) << "Invalid"
                        << std::setw(10) << "-"
                        << '\n';

                    continue;
                }

                const auto byteSize =
                    sizeResult.value();

                std::cout
                    << std::setw(10) << info.recordSize
                    << std::setw(10) << byteSize;

                if (info.array.empty())
                {
                    std::cout
                        << std::setw(10) << "-";
                }
                else
                {
                    const auto endOffset =
                        static_cast<std::size_t>(
                            info.array.offset) + byteSize;

                    std::cout
                        << std::setw(10) << endOffset;
                }

                std::cout << '\n';
            }
        }

        void printGeometrySummary(
            const SkinHeader& header)
        {
            std::cout
                << "\n========================================\n"
                << "SKIN geometry summary\n"
                << "========================================\n\n";

            std::cout
                << "Vertex lookup entries: "
                << header.vertexLookup.count << '\n'
                << "Triangle indices:      "
                << header.triangleIndices.count << '\n'
                << "Complete triangles:    "
                << header.triangleIndices.count / 3 << '\n'
                << "Remaining indices:     "
                << header.triangleIndices.count % 3 << '\n'
                << "Bone index records:    "
                << header.boneIndices.count << '\n'
                << "Submeshes:             "
                << header.submeshes.count << '\n'
                << "Texture units:         "
                << header.textureUnits.count << '\n'
                << "Shadow batches:        "
                << header.shadowBatches.count << '\n';

            if (header.triangleIndices.count % 3 != 0)
            {
                std::cout
                    << "\nWarning: Triangle index count "
                    << "is not divisible by three.\n";
            }

            if (header.vertexLookup.count !=
                header.boneIndices.count)
            {
                std::cout
                    << "\nWarning: Vertex lookup and "
                    << "bone index counts differ.\n";
            }
        }

        bool isIdentityLookup(
            std::span<const std::uint16_t> lookup)
        {
            for (std::size_t i = 0; i < lookup.size(); ++i)
            {
                if (lookup[i] != i)
                {
                    return false;
                }
            }

            return true;
        }

        void printIndexRange(
            const char* label,
            std::span<const std::uint16_t> values)
        {
            std::cout << label;

            if (values.empty())
            {
                std::cout << "Empty\n";
                return;
            }

            const auto [minIt, maxIt] =
                std::minmax_element(
                    values.begin(),
                    values.end());

            std::cout
                << *minIt
                << " - "
                << *maxIt
                << '\n';
        }

        void printTopologyInfo(
            const SkinTopology& topology,
            std::span<const std::uint16_t> resolved)
        {
            std::cout
                << "\n========================================\n"
                << "SKIN decoded topology\n"
                << "========================================\n\n";

            std::cout
                << "Decoded lookup entries: "
                << topology.vertexLookupCount() << '\n'
                << "Decoded indices:        "
                << topology.triangleIndexCount() << '\n'
                << "Decoded triangles:      "
                << topology.triangleCount() << '\n'
                << "Resolved indices:       "
                << resolved.size() << '\n'
                << "Identity lookup:        "
                << (isIdentityLookup(topology.vertexLookup())
                    ? "Yes" : "No")
                << '\n';

            std::cout << '\n';

            printIndexRange(
                "Vertex lookup range:    ",
                topology.vertexLookup());

            printIndexRange(
                "Raw index range:        ",
                topology.triangleIndices());

            printIndexRange(
                "Resolved index range:   ",
                resolved);

            const auto raw = topology.triangleIndices();

            const auto previewCount =
                std::min<std::size_t>(
                    topology.triangleCount(), 10);

            std::cout << "\nFirst triangles:\n\n";

            std::cout
                << std::left
                << std::setw(12) << "Triangle"
                << std::setw(24) << "Raw indices"
                << "Resolved M2 indices\n";

            std::cout << std::string(60, '-') << '\n';

            for (std::size_t i = 0;
                i < previewCount;
                ++i)
            {
                const auto offset = i * 3;

                const auto rawString =
                    std::to_string(raw[offset]) + ", " +
                    std::to_string(raw[offset + 1]) + ", " +
                    std::to_string(raw[offset + 2]);

                const auto resolvedString =
                    std::to_string(resolved[offset]) + ", " +
                    std::to_string(resolved[offset + 1]) + ", " +
                    std::to_string(resolved[offset + 2]);

                std::cout
                    << std::left
                    << std::setw(12) << i
                    << std::setw(24) << rawString
                    << resolvedString
                    << '\n';
            }

            std::cout << std::right;
        }

        core::Result<void> exportIndexArrayCsv(
            const std::filesystem::path& outputPath,
            std::span<const std::uint16_t> values,
            const char* valueColumnName)
        {
            std::ofstream output{
                outputPath,
                std::ios::out | std::ios::trunc
            };

            if (!output)
            {
                return core::Result<void>::failure({
                    core::ErrorCode::FileOpenFailed,
                    "Failed to open CSV: " +
                        outputPath.string(),
                    std::nullopt
                    });
            }

            output.imbue(std::locale::classic());

            output
                << "index,"
                << valueColumnName
                << '\n';

            for (std::size_t i = 0; i < values.size(); ++i)
            {
                output
                    << i << ','
                    << values[i] << '\n';
            }

            output.close();

            if (!output)
            {
                return core::Result<void>::failure({
                    core::ErrorCode::FileWriteFailed,
                    "Failed to write CSV: " +
                        outputPath.string(),
                    std::nullopt
                    });
            }

            return core::Result<void>::success();
        }

        core::Result<void> exportTrianglesCsv(
            const std::filesystem::path& outputPath,
            std::span<const std::uint16_t> indices)
        {
            if (indices.size() % 3 != 0)
            {
                return core::Result<void>::failure({
                    core::ErrorCode::InvalidData,
                    "Cannot export incomplete triangles.",
                    std::nullopt
                    });
            }

            std::ofstream output{
                outputPath,
                std::ios::out | std::ios::trunc
            };

            if (!output)
            {
                return core::Result<void>::failure({
                    core::ErrorCode::FileOpenFailed,
                    "Failed to open triangle CSV: " +
                        outputPath.string(),
                    std::nullopt
                    });
            }

            output.imbue(std::locale::classic());

            output << "triangle,v0,v1,v2\n";

            for (std::size_t i = 0;
                i < indices.size();
                i += 3)
            {
                output
                    << i / 3
                    << ',' << indices[i]
                    << ',' << indices[i + 1]
                    << ',' << indices[i + 2]
                    << '\n';
            }

            output.close();

            if (!output)
            {
                return core::Result<void>::failure({
                    core::ErrorCode::FileWriteFailed,
                    "Failed to write triangle CSV: " +
                        outputPath.string(),
                    std::nullopt
                    });
            }

            return core::Result<void>::success();
        }

        core::Result<void> exportTopologyCsv(
            const std::filesystem::path& skinPath,
            const SkinTopology& topology,
            std::span<const std::uint16_t> resolved)
        {
            auto lookupPath = skinPath;
            auto indicesPath = skinPath;
            auto trianglesPath = skinPath;

            lookupPath.replace_extension(".lookup.csv");
            indicesPath.replace_extension(".indices.csv");
            trianglesPath.replace_extension(".triangles.csv");

            const auto lookupResult = exportIndexArrayCsv(
                lookupPath,
                topology.vertexLookup(),
                "m2VertexIndex");

            if (!lookupResult)
            {
                return lookupResult;
            }

            std::cout
                << "Exported: "
                << lookupPath.string()
                << '\n';

            const auto indicesResult = exportIndexArrayCsv(
                indicesPath,
                topology.triangleIndices(),
                "lookupIndex");

            if (!indicesResult)
            {
                return indicesResult;
            }

            std::cout
                << "Exported: "
                << indicesPath.string()
                << '\n';

            const auto trianglesResult = exportTrianglesCsv(
                trianglesPath,
                resolved);

            if (!trianglesResult)
            {
                return trianglesResult;
            }

            std::cout
                << "Exported: "
                << trianglesPath.string()
                << '\n';

            return core::Result<void>::success();
        }

        core::Result<void> validateAgainstM2(
            const SkinTopology& topology,
            const std::filesystem::path& m2Path)
        {
            std::cout
                << "\n========================================\n"
                << "M2 cross-file validation\n"
                << "========================================\n\n";

            std::cout
                << "M2 file: "
                << m2Path.string()
                << '\n';

            auto fileResult =
                io::BinaryFile::load(m2Path);

            if (!fileResult)
            {
                return core::Result<void>::failure(
                    std::move(fileResult).error());
            }

            auto containerResult =
                formats::m2::M2ContainerParser::parseOwned(
                    std::move(fileResult).value().releaseData());

            if (!containerResult)
            {
                return core::Result<void>::failure(
                    std::move(containerResult).error());
            }

            auto headerResult =
                formats::m2::M2HeaderParser::parse(
                    containerResult.value().modelData());

            if (!headerResult)
            {
                return core::Result<void>::failure(
                    std::move(headerResult).error());
            }

            const auto& header = headerResult.value();

            std::cout
                << "M2 model name:         "
                << header.name << '\n'
                << "M2 version:            "
                << header.version << '\n'
                << "M2 vertex count:       "
                << header.vertices.count << '\n'
                << "SKIN lookup entries:   "
                << topology.vertexLookupCount() << '\n';

            const auto validation =
                topology.validateM2VertexReferences(
                    header.vertices.count);

            if (!validation)
            {
                return validation;
            }

            std::cout
                << "\nAll SKIN lookup entries reference "
                << "valid M2 vertex indices.\n";

            return core::Result<void>::success();
        }

        void printSubmeshInfo(
            std::span<const formats::skin::SkinSubmesh> submeshes)
        {
            std::cout
                << "\n========================================\n"
                << "SKIN decoded submeshes\n"
                << "========================================\n\n"
                << "Decoded submeshes: "
                << submeshes.size() << "\n\n";

            const auto oldFlags = std::cout.flags();
            const auto oldPrecision = std::cout.precision();

            std::cout
                << std::fixed
                << std::setprecision(9);

            for (std::size_t i = 0; i < submeshes.size(); ++i)
            {
                const auto& submesh = submeshes[i];

                std::cout
                    << "Submesh array index: " << i << '\n'
                    << "Submesh ID:          "
                    << submesh.submeshId << '\n'
                    << "Level:               "
                    << submesh.level << "\n\n"

                    << "Vertex start:        "
                    << submesh.vertexStart << '\n'
                    << "Vertex count:        "
                    << submesh.vertexCount << "\n\n"

                    << "Triangle start:      "
                    << submesh.triangleStart << '\n'
                    << "Index count:         "
                    << submesh.triangleCount << '\n'
                    << "Complete triangles:  "
                    << submesh.triangleCount / 3 << '\n'
                    << "Remaining indices:   "
                    << submesh.triangleCount % 3 << "\n\n"

                    << "Bone count:          "
                    << submesh.boneCount << '\n'
                    << "Bone start:          "
                    << submesh.boneStart << '\n'
                    << "Bone influences:     "
                    << submesh.boneInfluences << '\n'
                    << "Center bone index:   "
                    << submesh.centerBoneIndex << "\n\n"

                    << "Center position:\n"
                    << "  ("
                    << submesh.centerPosition.x << ", "
                    << submesh.centerPosition.y << ", "
                    << submesh.centerPosition.z << ")\n\n"

                    << "Sort center position:\n"
                    << "  ("
                    << submesh.sortCenterPosition.x << ", "
                    << submesh.sortCenterPosition.y << ", "
                    << submesh.sortCenterPosition.z << ")\n\n"

                    << "Sort radius:\n"
                    << "  " << submesh.sortRadius << "\n\n";

                if (i + 1 < submeshes.size())
                {
                    std::cout
                        << "----------------------------------------\n\n";
                }
            }

            std::cout.flags(oldFlags);
            std::cout.precision(oldPrecision);
        }

        void printTextureUnitInfo(
            std::span<const formats::skin::SkinTextureUnit> units)
        {
            std::cout
                << "\n========================================\n"
                << "SKIN decoded texture units\n"
                << "========================================\n\n"
                << "Decoded texture units: "
                << units.size() << "\n\n";

            const auto oldFlags = std::cout.flags();

            for (std::size_t i = 0; i < units.size(); ++i)
            {
                const auto& unit = units[i];

                std::cout
                    << "Texture unit index: " << i << "\n\n"

                    << "Flags:                 "
                    << static_cast<unsigned int>(unit.flags)
                    << " (0x"
                    << std::hex
                    << static_cast<unsigned int>(unit.flags)
                    << std::dec << ")\n"

                    << "Priority:              "
                    << static_cast<int>(unit.priority) << '\n'

                    << "Shader ID:             "
                    << unit.shaderId
                    << " (0x"
                    << std::hex << unit.shaderId
                    << std::dec << ")\n"

                    << "Flags2:                "
                    << unit.flags2
                    << " (0x"
                    << std::hex << unit.flags2
                    << std::dec << ")\n\n"

                    << "Skin section index:    "
                    << unit.skinSectionIndex << '\n'

                    << "Color index:           "
                    << unit.colorIndex;

                if (unit.colorIndex == 0xFFFFu)
                {
                    std::cout << " (None)";
                }

                std::cout
                    << '\n'
                    << "Material index:        "
                    << unit.materialIndex << '\n'

                    << "Material layer:        "
                    << unit.materialLayer << "\n\n"

                    << "Texture count:         "
                    << unit.textureCount << '\n'

                    << "Texture combo index:   "
                    << unit.textureComboIndex << '\n'

                    << "TexCoord combo index:  "
                    << unit.textureCoordComboIndex << '\n'

                    << "TexWeight combo index: "
                    << unit.textureWeightComboIndex << '\n'

                    << "TexTrans combo index:  "
                    << unit.textureTransformComboIndex << "\n\n";

                if (i + 1 < units.size())
                {
                    std::cout
                        << "----------------------------------------\n\n";
                }
            }

            std::cout.flags(oldFlags);
        }

        void printRenderingRelationships(
            std::span<const formats::skin::SkinSubmesh> submeshes,
            std::span<const formats::skin::SkinTextureUnit> units)
        {
            std::cout
                << "\n========================================\n"
                << "SKIN rendering relationships\n"
                << "========================================\n\n";

            std::size_t validReferences = 0;

            std::cout
                << std::left
                << std::setw(10) << "Batch"
                << std::setw(12) << "Section"
                << std::setw(12) << "Submesh ID"
                << std::setw(12) << "Indices"
                << std::setw(12) << "Material"
                << std::setw(10) << "Textures"
                << '\n'
                << "------------------------------------------------"
                << "--------------------\n";

            for (std::size_t i = 0; i < units.size(); ++i)
            {
                const auto& unit = units[i];

                std::cout
                    << std::setw(10) << i
                    << std::setw(12) << unit.skinSectionIndex;

                if (unit.skinSectionIndex < submeshes.size())
                {
                    const auto& submesh =
                        submeshes[unit.skinSectionIndex];

                    std::cout
                        << std::setw(12) << submesh.submeshId
                        << std::setw(12) << submesh.triangleCount;

                    ++validReferences;
                }
                else
                {
                    std::cout
                        << std::setw(12) << "INVALID"
                        << std::setw(12) << "-";
                }

                std::cout
                    << std::setw(12) << unit.materialIndex
                    << std::setw(10) << unit.textureCount
                    << '\n';
            }

            std::cout
                << std::right
                << "\nValid submesh references: "
                << validReferences
                << " / "
                << units.size()
                << '\n';

            if (validReferences != units.size())
            {
                std::cout
                    << "WARNING: One or more texture units "
                    << "reference an invalid submesh.\n";
            }
        }

        constexpr std::string_view coordinateSourceName(
            assets::TextureCoordinateSource source) noexcept
        {
            using Source = assets::TextureCoordinateSource;

            switch (source)
            {
            case Source::ConstantZero:
                return "Constant zero";

            case Source::UV0:
                return "UV0";

            case Source::UV1:
                return "UV1";

            case Source::Environment:
                return "Environment";

            default:
                return "Unknown";
            }
        }

        constexpr std::string_view textureTransformSlotName(
            assets::TextureTransformSlot slot) noexcept
        {
            using Slot = assets::TextureTransformSlot;

            switch (slot)
            {
            case Slot::None:
                return "None";

            case Slot::First:
                return "First";

            case Slot::Second:
                return "Second";

            default:
                return "Unknown";
            }
        }

        void printVertexCoordinateLayout(
            const assembly::M2VertexCoordinateLayout& layout)
        {
            std::cout << "\n  Vertex coordinate layout:\n";

            for (std::size_t i = 0;
                i < layout.coordinates.size();
                ++i)
            {
                const auto& coordinate = layout.coordinates[i];

                std::cout
                    << "    Output " << i << ":\n";

                std::cout
                    << "      Source:         "
                    << coordinateSourceName(coordinate.source)
                    << '\n';

                std::cout
                    << "      Transform slot: "
                    << textureTransformSlotName(
                        coordinate.transformSlot)
                    << '\n';
            }

            std::cout
                << "    Environment mapping: "
                << (layout.usesEnvironmentMapping() ? "Yes" : "No")
                << '\n';

            std::cout
                << "    Texture transforms:  "
                << (layout.usesTextureTransforms() ? "Yes" : "No")
                << '\n';

            std::cout
                << "    Edge fade:           "
                << (layout.edgeFade ? "Yes" : "No")
                << '\n';

            std::cout
                << "    Resolution status:   "
                << (layout.isRecognized()
                    ? "Recognized"
                    : "Unrecognized")
                << '\n';
        }

        void printShaderDependencies(
            std::string_view name,
            const assembly::M2ShaderDependencies& dependencies)
        {
            std::cout << "    " << name << ":\n";

            if (dependencies.empty())
            {
                std::cout << "      None\n";
                return;
            }

            for (std::size_t i = 0;
                i < assembly::M2PixelTextureSlotCount;
                ++i)
            {
                if (!dependencies.usesTexture(i))
                {
                    continue;
                }

                std::cout
                    << "      Texture slot " << i << ": ";

                const bool usesRgb =
                    dependencies.usesTextureRgb(i);

                const bool usesAlpha =
                    dependencies.usesTextureAlpha(i);

                if (usesRgb && usesAlpha)
                {
                    std::cout << "RGB + Alpha";
                }
                else if (usesRgb)
                {
                    std::cout << "RGB";
                }
                else
                {
                    std::cout << "Alpha";
                }

                std::cout << '\n';
            }

            for (std::size_t i = 0;
                i < assembly::M2TextureWeightSlotCount;
                ++i)
            {
                if (dependencies.usesTextureWeight(i))
                {
                    std::cout
                        << "      Texture weight slot "
                        << i << '\n';
                }
            }
        }

        void printPixelShaderTraits(
            const assembly::M2PixelShaderTraits& traits,
            const assembly::M2VertexCoordinateLayout& layout,
            std::size_t declaredTextureCount)
        {
            std::cout << "\n  Pixel shader traits:\n";

            std::cout
                << "    Resolution status: "
                << (traits.isRecognized()
                    ? "Recognized"
                    : "Unrecognized")
                << '\n';

            if (!traits.isRecognized())
            {
                return;
            }

            std::cout
                << "    Supports alpha discard: "
                << (traits.canDiscard ? "Yes" : "No")
                << '\n';

            std::cout
                << "    Calculates discard alpha: "
                << (traits.calculatesDiscardAlpha() ? "Yes" : "No")
                << '\n';

            std::cout
                << "    Calculates specular: "
                << (traits.calculatesSpecular() ? "Yes" : "No")
                << '\n';

            std::cout
                << "    Specular applied in preview: No\n";

            std::cout << '\n';

            printShaderDependencies(
                "Diffuse dependencies",
                traits.diffuse);

            printShaderDependencies(
                "Discard alpha dependencies",
                traits.discardAlpha);

            printShaderDependencies(
                "Specular dependencies",
                traits.specular);

            printShaderDependencies(
                "All calculation dependencies",
                traits.allCalculationDependencies());

            printShaderDependencies(
                "Potential preview dependencies",
                traits.previewDependencies());

            std::cout << "\n    Texture sampling relationships:\n";

            const auto dependencies =
                traits.allCalculationDependencies();

            const auto previewDependencies =
                traits.previewDependencies();

            for (std::size_t i = 0;
                i < traits.coordinateOutputs.size();
                ++i)
            {
                std::cout
                    << "      Texture slot " << i << ":\n";

                std::cout
                    << "        Declared by batch: "
                    << (i < declaredTextureCount ? "Yes" : "No")
                    << '\n';

                std::cout
                    << "        Used by calculations: "
                    << (dependencies.usesTexture(i) ? "Yes" : "No")
                    << '\n';

                std::cout
                    << "        Potential preview usage: "
                    << (previewDependencies.usesTexture(i)
                        ? "Yes"
                        : "No")
                    << '\n';

                const auto output =
                    traits.coordinateOutputs[i];

                std::cout
                    << "        Coordinate output: "
                    << static_cast<unsigned int>(output)
                    << '\n';

                if (!layout.isRecognized() ||
                    output >= layout.coordinates.size())
                {
                    std::cout
                        << "        Coordinate source: Unknown\n";

                    continue;
                }

                const auto& coordinate =
                    layout.coordinates[output];

                std::cout
                    << "        Coordinate source: "
                    << coordinateSourceName(coordinate.source)
                    << '\n';

                std::cout
                    << "        Transform slot: "
                    << textureTransformSlotName(
                        coordinate.transformSlot)
                    << '\n';
            }
        }

        void printResolvedShaderInfo(
            std::span<const formats::skin::SkinTextureUnit> textureUnits)
        {
            std::cout << "\nResolved Shader Information\n";
            std::cout << "---------------------------\n";

            std::size_t recognizedCount = 0;
            std::size_t unknownCount = 0;

            std::size_t bitEncodedCount = 0;
            std::size_t tableEncodedCount = 0;

            std::size_t recognizedLayoutCount = 0;
            std::size_t unknownLayoutCount = 0;

            std::size_t environmentMappingCount = 0;
            std::size_t textureTransformCount = 0;
            std::size_t edgeFadeCount = 0;

            std::size_t recognizedTraitsCount = 0;
            std::size_t unknownTraitsCount = 0;

            std::size_t alphaDiscardSupportCount = 0;
            std::size_t specularCalculationCount = 0;
            std::size_t textureWeightUsageCount = 0;
            std::size_t coordinateOverrideCount = 0;
            std::size_t undeclaredTextureDependencyCount = 0;

            const auto originalFlags = std::cout.flags();
            const auto originalFill = std::cout.fill();

            for (std::size_t i = 0; i < textureUnits.size(); ++i)
            {
                const auto& textureUnit = textureUnits[i];

                const auto selection =
                    assembly::M2ShaderResolver::resolve(
                        textureUnit.textureCount,
                        textureUnit.shaderId);

                const auto coordinateLayout =
                    assembly::M2VertexCoordinateResolver::resolve(
                        selection.vertexShader);

                std::cout << "\nBatch " << i << ":\n";

                std::cout
                    << "  Skin section index: "
                    << textureUnit.skinSectionIndex << '\n';

                std::cout
                    << "  Material index:     "
                    << textureUnit.materialIndex << '\n';

                std::cout
                    << "  Texture count:      "
                    << selection.textureCount << '\n';

                std::cout
                    << "  Native shader ID:   "
                    << selection.nativeShaderId
                    << " (0x"
                    << std::hex
                    << std::uppercase
                    << std::setw(4)
                    << std::setfill('0')
                    << selection.nativeShaderId
                    << ")\n";

                std::cout.flags(originalFlags);
                std::cout.fill(originalFill);

                if (selection.isTableEncoded())
                {
                    ++tableEncodedCount;

                    std::cout
                        << "  Encoding:           Table indexed\n";

                    std::cout
                        << "  Table index:        "
                        << (selection.nativeShaderId &
                            assembly::M2ShaderTableIndexMask)
                        << '\n';
                }
                else
                {
                    ++bitEncodedCount;

                    std::cout
                        << "  Encoding:           Bit encoded\n";
                }

                std::cout
                    << "  Vertex shader:      "
                    << assembly::vertexShaderName(
                        selection.vertexShader)
                    << '\n';

                std::cout
                    << "  Vertex shader ID:   "
                    << static_cast<unsigned int>(
                        selection.vertexShader)
                    << '\n';

                std::cout
                    << "  Pixel shader:       "
                    << assembly::pixelShaderName(
                        selection.pixelShader)
                    << '\n';

                std::cout
                    << "  Pixel shader ID:    "
                    << static_cast<unsigned int>(
                        selection.pixelShader)
                    << '\n';

                if (selection.isRecognized())
                {
                    ++recognizedCount;

                    std::cout
                        << "  Resolution status:  Recognized\n";
                }
                else
                {
                    ++unknownCount;

                    std::cout
                        << "  Resolution status:  Unrecognized\n";
                }

                printVertexCoordinateLayout(coordinateLayout);

                if (coordinateLayout.isRecognized())
                {
                    ++recognizedLayoutCount;

                    if (coordinateLayout.usesEnvironmentMapping())
                    {
                        ++environmentMappingCount;
                    }

                    if (coordinateLayout.usesTextureTransforms())
                    {
                        ++textureTransformCount;
                    }

                    if (coordinateLayout.edgeFade)
                    {
                        ++edgeFadeCount;
                    }
                }
                else
                {
                    ++unknownLayoutCount;
                }

                const auto pixelTraits =
                    assembly::M2PixelShaderTraitsResolver::resolve(
                        selection.pixelShader);

                printPixelShaderTraits(
                    pixelTraits,
                    coordinateLayout,
                    textureUnit.textureCount);

                if (pixelTraits.isRecognized())
                {
                    ++recognizedTraitsCount;

                    if (pixelTraits.canDiscard)
                    {
                        ++alphaDiscardSupportCount;
                    }

                    if (pixelTraits.calculatesSpecular())
                    {
                        ++specularCalculationCount;
                    }

                    const auto dependencies =
                        pixelTraits.allCalculationDependencies();

                    if (dependencies.textureWeightMask != 0)
                    {
                        ++textureWeightUsageCount;
                    }

                    constexpr std::array<std::uint8_t, 4>
                        defaultCoordinates{ 0, 1, 2, 1 };

                    if (pixelTraits.coordinateOutputs !=
                        defaultCoordinates)
                    {
                        ++coordinateOverrideCount;
                    }

                    bool hasUndeclaredDependency = false;

                    for (std::size_t slot = 0;
                        slot < assembly::M2PixelTextureSlotCount;
                        ++slot)
                    {
                        if (dependencies.usesTexture(slot) &&
                            slot >= textureUnit.textureCount)
                        {
                            hasUndeclaredDependency = true;

                            std::cout
                                << "    Warning: Shader references "
                                << "undeclared texture slot "
                                << slot << '\n';
                        }
                    }

                    if (hasUndeclaredDependency)
                    {
                        ++undeclaredTextureDependencyCount;
                    }
                }
                else
                {
                    ++unknownTraitsCount;
                }
            }

            std::cout << "\nShader Resolution Summary\n";
            std::cout << "-------------------------\n";

            std::cout
                << "Total rendering batches:  "
                << textureUnits.size() << '\n';

            std::cout
                << "Recognized shaders:       "
                << recognizedCount << '\n';

            std::cout
                << "Unrecognized shaders:     "
                << unknownCount << '\n';

            std::cout
                << "Bit-encoded shaders:      "
                << bitEncodedCount << '\n';

            std::cout
                << "Table-encoded shaders:    "
                << tableEncodedCount << '\n';

            std::cout
                << "Shader resolution:        "
                << (textureUnits.empty()
                    ? "NO BATCHES"
                    : unknownCount == 0
                    ? "COMPLETE"
                    : "PARTIAL")
                << '\n';

            std::cout.flags(originalFlags);
            std::cout.fill(originalFill);

            std::cout << "\nVertex Coordinate Resolution Summary\n";
            std::cout << "------------------------------------\n";

            std::cout
                << "Total rendering batches:       "
                << textureUnits.size() << '\n';

            std::cout
                << "Recognized coordinate layouts: "
                << recognizedLayoutCount << '\n';

            std::cout
                << "Unknown coordinate layouts:    "
                << unknownLayoutCount << '\n';

            std::cout
                << "Batches with environment maps:  "
                << environmentMappingCount << '\n';

            std::cout
                << "Batches using transform slots: "
                << textureTransformCount << '\n';

            std::cout
                << "Batches with edge fade:         "
                << edgeFadeCount << '\n';

            std::cout
                << "Coordinate resolution:         "
                << (textureUnits.empty()
                    ? "NO BATCHES"
                    : unknownLayoutCount == 0
                    ? "COMPLETE"
                    : "PARTIAL")
                << '\n';

            std::cout << "\nPixel Shader Traits Summary\n";
            std::cout << "---------------------------\n";

            std::cout
                << "Total rendering batches:          "
                << textureUnits.size() << '\n';

            std::cout
                << "Recognized pixel shader traits:   "
                << recognizedTraitsCount << '\n';

            std::cout
                << "Unknown pixel shader traits:      "
                << unknownTraitsCount << '\n';

            std::cout
                << "Batches supporting alpha discard: "
                << alphaDiscardSupportCount << '\n';

            std::cout
                << "Batches calculating specular:     "
                << specularCalculationCount << '\n';

            std::cout
                << "Batches referencing weights:      "
                << textureWeightUsageCount << '\n';

            std::cout
                << "Batches overriding coordinates:   "
                << coordinateOverrideCount << '\n';

            std::cout
                << "Batches with undeclared textures: "
                << undeclaredTextureDependencyCount << '\n';

            std::cout
                << "Pixel shader traits resolution:   "
                << (textureUnits.empty()
                    ? "NO BATCHES"
                    : unknownTraitsCount == 0
                    ? "COMPLETE"
                    : "PARTIAL")
                << '\n';
        }
    }

    int runSkinInspector(
        const std::filesystem::path& path,
        const std::optional<std::filesystem::path>& m2Path)
    {
        std::cout
            << "========================================\n"
            << "WoW SKIN Inspector\n"
            << "========================================\n\n"
            << "File: " << path.string() << '\n';

        const auto fileResult =
            io::BinaryFile::load(path);

        if (!fileResult)
        {
            printError(fileResult.error());

            std::cerr
                << "\nFile loading: FAILED\n";

            return 1;
        }

        const auto& file = fileResult.value();

        const auto headerResult =
            SkinHeaderParser::parse(file.data());

        if (!headerResult)
        {
            printError(headerResult.error());

            std::cerr
                << "\nError offsets are relative "
                << "to the beginning of the SKIN file.\n"
                << "SKIN header validation: FAILED\n";

            return 1;
        }

        const auto& header = headerResult.value();

        printHeaderInfo(header, file.size());
        printArrayDescriptors(header);
        printGeometrySummary(header);

        std::cout
            << "\n========================================\n"
            << "SKIN header validation: PASSED\n"
            << "========================================\n";

        const auto topologyResult =
            SkinTopologyParser::parse(
                file.data(),
                header);

        if (!topologyResult)
        {
            printError(topologyResult.error());

            std::cerr
                << "\nError offsets are relative "
                << "to the beginning of the SKIN file.\n"
                << "SKIN topology validation: FAILED\n";

            return 1;
        }

        const auto& topology = topologyResult.value();

        const auto resolved =
            topology.resolveTriangleIndices();

        printTopologyInfo(topology, resolved);

        std::cout
            << "\n========================================\n"
            << "SKIN topology validation: PASSED\n"
            << "========================================\n";

        const auto submeshResult =
            formats::skin::SkinSubmeshParser::parse(
                file.data(),
                header.submeshes);

        if (!submeshResult)
        {
            printError(submeshResult.error());

            std::cerr
                << "Error offset is relative to the "
                << "beginning of the SKIN file.\n"
                << "SKIN submesh parsing: FAILED\n";

            return 1;
        }

        const auto& submeshes = submeshResult.value();

        printSubmeshInfo(submeshes);

        std::cout
            << "========================================\n"
            << "SKIN submesh parsing: PASSED\n"
            << "========================================\n";

        const auto textureUnitResult =
            formats::skin::SkinTextureUnitParser::parse(
                file.data(),
                header.textureUnits);

        if (!textureUnitResult)
        {
            printError(textureUnitResult.error());

            std::cerr
                << "Error offset is relative to the "
                << "beginning of the SKIN file.\n"
                << "SKIN texture unit parsing: FAILED\n";

            return 1;
        }

        const auto& textureUnits =
            textureUnitResult.value();

        printTextureUnitInfo(textureUnits);
        printResolvedShaderInfo(textureUnitResult.value());

        std::cout
            << "========================================\n"
            << "SKIN texture unit parsing: PASSED\n"
            << "========================================\n";

        printRenderingRelationships(
            submeshes,
            textureUnits);

        if (m2Path)
        {
            const auto validation =
                validateAgainstM2(topology, *m2Path);

            if (!validation)
            {
                printError(validation.error());

                std::cerr
                    << "\nM2 cross-file validation: FAILED\n";

                return 1;
            }

            std::cout
                << "\nM2 cross-file validation: PASSED\n";
        }
        else
        {
            std::cout
                << "\nM2 cross-file validation: SKIPPED\n"
                << "No M2 file supplied.\n";
        }

        std::cout
            << "\n========================================\n"
            << "SKIN topology CSV export\n"
            << "========================================\n\n";

        const auto exportResult =
            exportTopologyCsv(path, topology, resolved);

        if (!exportResult)
        {
            printError(exportResult.error());

            std::cerr
                << "\nSKIN topology CSV export: FAILED\n";

            return 1;
        }

        std::cout
            << "\nSKIN topology CSV export: PASSED\n";

        return 0;
    }
}