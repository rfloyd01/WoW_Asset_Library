#include "wow/exporters/ObjModelExporter.h"

#include <algorithm>
#include <cstddef>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>

#include "wow/core/Error.h"
#include "wow/assembly/M2VertexShader.h"
#include "wow/assembly/M2PixelShader.h"

#include "wow/exporters/ObjMaterialMapper.h"
#include "wow/exporters/ObjTextureExporter.h"
#include "wow/exporters/MtlWriter.h"

namespace wow::exporters
{
    namespace
    {
        using Path = std::filesystem::path;

        using ExportResult =
            core::Result<ObjModelExportReport>;

        using ValidationResult =
            core::Result<void>;

        struct PackagePaths
        {
            Path directory;
            Path objPath;
            Path mtlPath;

            std::string materialLibrary;
        };

        using PathResult =
            core::Result<PackagePaths>;

        core::Error withContext(
            core::Error error,
            std::string_view operation)
        {
            error.message =
                "OBJ model export [" +
                std::string(operation) +
                "]: " +
                error.message;

            return error;
        }

        ValidationResult batchError(
            std::size_t batchIndex,
            std::string_view message,
            core::ErrorCode code =
            core::ErrorCode::UnsupportedFormat)
        {
            return ValidationResult::failure({
                code,
                "Render batch " +
                    std::to_string(batchIndex) +
                    ": " +
                    std::string(message),
                std::nullopt
                });
        }

        bool isSafeFilenameCharacter(
            char character) noexcept
        {
            return
                (character >= 'a' &&
                    character <= 'z') ||

                (character >= 'A' &&
                    character <= 'Z') ||

                (character >= '0' &&
                    character <= '9') ||

                character == '_' ||
                character == '-';
        }

        bool isReservedFilename(
            std::string name)
        {
            for (auto& character : name)
            {
                if (character >= 'a' &&
                    character <= 'z')
                {
                    character =
                        static_cast<char>(
                            character - 'a' + 'A');
                }
            }

            if (name == "CON" ||
                name == "PRN" ||
                name == "AUX" ||
                name == "NUL")
            {
                return true;
            }

            if (name.size() == 4 &&
                name[3] >= '0' &&
                name[3] <= '9')
            {
                return
                    name.starts_with("COM") ||
                    name.starts_with("LPT");
            }

            return false;
        }

        ValidationResult validateOptions(
            const ObjModelExportOptions& options)
        {
            const auto& stem =
                options.filenameStem;

            if (stem.empty() ||
                stem.front() == '-' ||
                !std::all_of(
                    stem.begin(),
                    stem.end(),
                    isSafeFilenameCharacter) ||
                isReservedFilename(stem))
            {
                return ValidationResult::failure({
                    core::ErrorCode::InvalidArgument,
                    "Invalid OBJ package filename stem.",
                    std::nullopt
                    });
            }

            if (options.geometryOptions.uvChannel != 0)
            {
                return ValidationResult::failure({
                    core::ErrorCode::UnsupportedFormat,
                    "Material-aware OBJ export requires UV0.",
                    std::nullopt
                    });
            }

            switch (options.geometryOptions.coordinateSystem)
            {
            case ObjCoordinateSystem::Native:
            case ObjCoordinateSystem::YUp:
                break;

            default:
                return ValidationResult::failure({
                    core::ErrorCode::InvalidArgument,
                    "Unknown OBJ coordinate system.",
                    std::nullopt
                    });
            }

            return ValidationResult::success();
        }

        ValidationResult validateNativeRendering(
            const assembly::ResolvedM2Model& resolved)
        {
            const auto batches =
                resolved.model.renderBatches();

            const auto& nativeBatches =
                resolved.resolvedRenderBatches;

            if (batches.size() != nativeBatches.size())
            {
                return ValidationResult::failure({
                    core::ErrorCode::InvalidData,
                    "Generic and native render batch "
                    "counts do not match.",
                    std::nullopt
                    });
            }

            for (std::size_t i = 0;
                i < nativeBatches.size();
                ++i)
            {
                const auto& native =
                    nativeBatches[i];

                if (native.nativeBatchIndex != i)
                {
                    return batchError(
                        i,
                        "Native batch index does not match "
                        "its array position.",
                        core::ErrorCode::InvalidData);
                }

                if (native.batch != batches[i])
                {
                    return batchError(
                        i,
                        "Native and generic render "
                        "batches do not match.",
                        core::ErrorCode::InvalidData);
                }

                if (native.resolvedMaterial.state !=
                    native.batch.material)
                {
                    return batchError(
                        i,
                        "Resolved material state does not "
                        "match the render batch.",
                        core::ErrorCode::InvalidData);
                }

                if (!native.isFullyResolved())
                {
                    return batchError(
                        i,
                        "Native rendering configuration "
                        "is not fully resolved.");
                }

                if (native.shaderSelection.vertexShader !=
                    assembly::M2VertexShader::Diffuse_T1)
                {
                    return batchError(
                        i,
                        "Unsupported native vertex shader.");
                }

                if (native.coordinateLayout.vertexShader !=
                    native.shaderSelection.vertexShader)
                {
                    return batchError(
                        i,
                        "Vertex coordinate layout does not "
                        "match the selected shader.",
                        core::ErrorCode::InvalidData);
                }

                if (native.nativeTextureUnit().textureCount != 1 ||
                    native.shaderSelection.textureCount != 1)
                {
                    return batchError(
                        i,
                        "OBJ export requires exactly one "
                        "native texture per render batch.");
                }

                if (native.materialLayer() != 0)
                {
                    return batchError(
                        i,
                        "Nonzero native material layers "
                        "are not supported.");
                }

                const auto blendMode =
                    native.batch.material.blendMode;

                const auto pixelShader =
                    native.shaderSelection.pixelShader;

                switch (blendMode)
                {
                case assets::BlendMode::Opaque:

                    if (pixelShader !=
                        assembly::M2PixelShader::Combiners_Opaque)
                    {
                        return batchError(
                            i,
                            "Unsupported opaque pixel shader.");
                    }

                    break;

                case assets::BlendMode::Masked:

                    if (pixelShader !=
                        assembly::M2PixelShader::Combiners_Mod)
                    {
                        return batchError(
                            i,
                            "Unsupported masked pixel shader.");
                    }

                    break;

                default:

                    return batchError(
                        i,
                        "Unsupported native blend mode.");
                }
            }

            return ValidationResult::success();
        }

        PathResult preparePackagePaths(
            const Path& outputDirectory,
            const ObjModelExportOptions& options)
        {
            if (outputDirectory.empty())
            {
                return PathResult::failure({
                    core::ErrorCode::InvalidArgument,
                    "OBJ package output directory is empty.",
                    std::nullopt
                    });
            }

            std::error_code error;

            auto directory =
                std::filesystem::absolute(
                    outputDirectory,
                    error);

            if (error)
            {
                return PathResult::failure({
                    core::ErrorCode::InvalidArgument,
                    "Failed to normalize output directory: " +
                        error.message(),
                    std::nullopt
                    });
            }

            directory =
                directory.lexically_normal();

            directory.make_preferred();

            const auto status =
                std::filesystem::status(
                    directory,
                    error);

            if (error &&
                error !=
                std::errc::no_such_file_or_directory)
            {
                return PathResult::failure({
                    core::ErrorCode::FileWriteFailed,
                    "Failed to inspect package directory: " +
                        error.message(),
                    std::nullopt
                    });
            }

            if (std::filesystem::exists(status))
            {
                if (!std::filesystem::is_directory(status))
                {
                    return PathResult::failure({
                        core::ErrorCode::FileWriteFailed,
                        "Package destination is not a directory.",
                        std::nullopt
                        });
                }

                error.clear();

                const bool empty =
                    std::filesystem::is_empty(
                        directory,
                        error);

                if (error)
                {
                    return PathResult::failure({
                        core::ErrorCode::FileWriteFailed,
                        "Failed to inspect package contents: " +
                            error.message(),
                        std::nullopt
                        });
                }

                if (!empty)
                {
                    return PathResult::failure({
                        core::ErrorCode::InvalidArgument,
                        "Package output directory must be empty.",
                        std::nullopt
                        });
                }
            }

            const auto objFilename =
                options.filenameStem + ".obj";

            const auto mtlFilename =
                options.filenameStem + ".mtl";

            return PathResult::success({
                directory,
                directory / objFilename,
                directory / mtlFilename,
                mtlFilename
                });
        }

        ValidationResult validateSerialization(
            const assets::ModelAsset& model,
            const ObjMaterialMapping& mapping,
            const PackagePaths& paths,
            const ObjWriteOptions& options)
        {
            {
                std::ostringstream output;

                const auto result =
                    ObjWriter::write(
                        output,
                        model,
                        mapping,
                        paths.materialLibrary,
                        options);

                if (!result)
                {
                    return ValidationResult::failure(
                        withContext(
                            result.error(),
                            "OBJ serialization preflight"));
                }
            }

            {
                std::ostringstream output;

                const auto result =
                    MtlWriter::write(
                        output,
                        mapping);

                if (!result)
                {
                    return ValidationResult::failure(
                        withContext(
                            result.error(),
                            "MTL serialization preflight"));
                }
            }

            return ValidationResult::success();
        }
    }

    core::Result<ObjModelExportReport>
        ObjModelExporter::exportModel(
            const assembly::ResolvedM2Model& model,
            const resources::AssetResourceIndex& index,
            const std::filesystem::path& outputDirectory,
            const ObjModelExportOptions& options)
    {
        const auto optionValidation =
            validateOptions(options);

        if (!optionValidation)
        {
            return ExportResult::failure(
                withContext(
                    optionValidation.error(),
                    "option validation"));
        }

        const auto nativeValidation =
            validateNativeRendering(model);

        if (!nativeValidation)
        {
            return ExportResult::failure(
                withContext(
                    nativeValidation.error(),
                    "native rendering validation"));
        }

        const auto paths =
            preparePackagePaths(
                outputDirectory,
                options);

        if (!paths)
        {
            return ExportResult::failure(
                withContext(
                    paths.error(),
                    "package path preparation"));
        }

        const auto mapping =
            ObjMaterialMapper::map(
                model.model);

        if (!mapping)
        {
            return ExportResult::failure(
                withContext(
                    mapping.error(),
                    "material mapping"));
        }

        const auto serialization =
            validateSerialization(
                model.model,
                mapping.value(),
                paths.value(),
                options.geometryOptions);

        if (!serialization)
        {
            return ExportResult::failure(
                serialization.error());
        }

        // Export textures first.

        auto textures =
            ObjTextureExporter::exportTextures(
                mapping.value(),
                index,
                paths.value().directory);

        if (!textures)
        {
            return ExportResult::failure(
                withContext(
                    textures.error(),
                    "texture export"));
        }

        // Ensure the package directory exists,
        // including for models without textures.

        std::error_code error;

        std::filesystem::create_directories(
            paths.value().directory,
            error);

        if (error)
        {
            return ExportResult::failure({
                core::ErrorCode::FileWriteFailed,
                "Failed to create OBJ package directory: " +
                    error.message(),
                std::nullopt
                });
        }

        // Export the material library.

        const auto mtl =
            MtlWriter::write(
                paths.value().mtlPath,
                mapping.value());

        if (!mtl)
        {
            return ExportResult::failure(
                withContext(
                    mtl.error(),
                    "MTL writing"));
        }

        // Export the OBJ entry point last.

        const auto obj =
            ObjWriter::write(
                paths.value().objPath,
                model.model,
                mapping.value(),
                paths.value().materialLibrary,
                options.geometryOptions);

        if (!obj)
        {
            return ExportResult::failure(
                withContext(
                    obj.error(),
                    "OBJ writing"));
        }

        return ExportResult::success({
            paths.value().objPath,
            paths.value().mtlPath,

            model.model.vertexCount(),
            model.model.indexCount(),
            model.model.triangleCount(),

            model.model.sectionCount(),
            mapping.value().materialCount(),

            std::move(textures.value())
            });
    }
}