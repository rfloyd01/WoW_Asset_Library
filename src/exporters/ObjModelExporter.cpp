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
#include "wow/io/PathUtils.h"
#include "wow/loaders/AssetLoadingContext.h"

#include "wow/exporters/ObjMaterialMapper.h"
#include "wow/exporters/ObjTextureExporter.h"
#include "wow/formats/obj/MtlWriter.h"

namespace wow::exporters
{
    namespace
    {
        using Path = std::filesystem::path;

        using ExportResult = core::Result<ObjModelExportReport>;

        using ValidationResult = core::Result<void>;

        struct PackagePaths
        {
            Path directory;
            Path objPath;
            Path mtlPath;

            std::string materialLibrary;
        };

        using PathResult = core::Result<PackagePaths>;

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
            case formats::obj::ObjCoordinateSystem::Native:
            case formats::obj::ObjCoordinateSystem::YUp:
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

        ValidationResult validateRendering(const assets::ModelAsset& model)
        {
            const auto batches = model.renderBatches();
            for (std::size_t i = 0; i < batches.size(); ++i)
            {
                const auto& batch = batches[i];
                const auto& material = model.materials()[batch.materialIndex];
                if (!batch.renderingMetadataResolved ||
                    material.shader.knowledge != assets::ShaderKnowledge::RecognizedPartial)
                    return batchError(i, "Rendering configuration is not fully resolved.");
                if (material.textureBindingCount() != 1)
                    return batchError(i, "OBJ export requires exactly one texture per render batch.");
                if (batch.materialLayer != 0)
                    return batchError(i, "Nonzero material layers are not supported.");
                const auto shading = material.shader.simpleTextureShading;
                switch (material.state.blendMode)
                {
                case assets::BlendMode::Opaque:
                    if (shading != assets::SimpleTextureShading::Opaque)
                        return batchError(i, "Unsupported opaque texture shading.");
                    break;
                case assets::BlendMode::Masked:
                    if (shading != assets::SimpleTextureShading::Modulate)
                        return batchError(i, "Unsupported masked texture shading.");
                    break;
                default:
                    return batchError(i, "Unsupported blend mode.");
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
                io::normalizeAbsolutePath(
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
            const formats::obj::ObjMaterialMapping& mapping,
            const PackagePaths& paths,
            const formats::obj::ObjWriteOptions& options)
        {
            {
                std::ostringstream output;

                auto result =
                    formats::obj::ObjWriter::write(
                        output,
                        model,
                        mapping,
                        paths.materialLibrary,
                        options);

                if (!result)
                {
                    return ValidationResult::failure(
                        withContext(
                            std::move(result).error(),
                            "OBJ serialization preflight"));
                }
            }

            {
                std::ostringstream output;

                auto result =
                    formats::obj::MtlWriter::write(
                        output,
                        mapping);

                if (!result)
                {
                    return ValidationResult::failure(
                        withContext(
                            std::move(result).error(),
                            "MTL serialization preflight"));
                }
            }

            return ValidationResult::success();
        }
    }

    core::Result<ObjModelExportReport>
        ObjModelExporter::exportModel(
            const assets::ModelAsset& model,
            loaders::AssetLoadingContext& context,
            const std::filesystem::path& outputDirectory,
            const ObjModelExportOptions& options)
    {
        auto optionValidation =
            validateOptions(options);

        if (!optionValidation)
        {
            return ExportResult::failure(
                withContext(
                    std::move(optionValidation).error(),
                    "option validation"));
        }

        auto renderingValidation =
            validateRendering(model);

        if (!renderingValidation)
        {
            return ExportResult::failure(
                withContext(
                    std::move(renderingValidation).error(),
                    "rendering validation"));
        }

        auto paths =
            preparePackagePaths(
                outputDirectory,
                options);

        if (!paths)
        {
            return ExportResult::failure(
                withContext(
                    std::move(paths).error(),
                    "package path preparation"));
        }

        auto mapping =
            ObjMaterialMapper::map(
                model, context.index().get());

        if (!mapping)
        {
            return ExportResult::failure(
                withContext(
                    std::move(mapping).error(),
                    "material mapping"));
        }

        auto serialization =
            validateSerialization(
                model,
                mapping.value(),
                paths.value(),
                options.geometryOptions);

        if (!serialization)
        {
            return ExportResult::failure(
                std::move(serialization).error());
        }

        // Export textures first.

        auto textures =
            ObjTextureExporter::exportTextures(
                mapping.value(),
                context,
                paths.value().directory);

        if (!textures)
        {
            return ExportResult::failure(
                withContext(
                    std::move(textures).error(),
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

        auto mtl =
            formats::obj::MtlWriter::write(
                paths.value().mtlPath,
                mapping.value());

        if (!mtl)
        {
            return ExportResult::failure(
                withContext(
                    std::move(mtl).error(),
                    "MTL writing"));
        }

        // Export the OBJ entry point last.

        auto obj =
            formats::obj::ObjWriter::write(
                paths.value().objPath,
                model,
                mapping.value(),
                paths.value().materialLibrary,
                options.geometryOptions);

        if (!obj)
        {
            return ExportResult::failure(
                withContext(
                    std::move(obj).error(),
                    "OBJ writing"));
        }

        return ExportResult::success({
            paths.value().objPath,
            paths.value().mtlPath,

            model.vertexCount(),
            model.indexCount(),
            model.triangleCount(),

            model.sectionCount(),
            mapping.value().materialCount(),

            std::move(textures.value())
            });
    }
}