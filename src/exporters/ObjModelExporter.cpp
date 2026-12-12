#include "wow/exporters/ObjModelExporter.h"

#include <atomic>
#include <chrono>
#include <cstddef>
#include <optional>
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
#include "wow/formats/obj/ObjWriter.h"
#include "wow/formats/obj/ObjTokenValidation.h"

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

        ValidationResult validateOptions(
            const ObjModelExportOptions& options)
        {
            const auto& stem =
                options.filenameStem;

            if (!formats::obj::isSafePackageStem(stem))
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

            directory = io::removeTrailingSeparator(std::move(directory));
            const auto status =
                std::filesystem::symlink_status(directory, error);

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

        // Stage under the same parent so publication does not cross filesystems.
        // The caller owns the destination exclusively during export. Never remove
        // a pre-existing nonempty destination or someone else's staging directory.
        class PackageStage
        {
        public:
            explicit PackageStage(Path destination)
                : m_destination(std::move(destination)) {}

            PackageStage(const PackageStage&) = delete;
            PackageStage& operator=(const PackageStage&) = delete;

            ~PackageStage()
            {
                if (!m_directory.empty())
                {
                    std::error_code ignored;
                    std::filesystem::remove_all(m_directory, ignored);
                }
            }

            [[nodiscard]] ValidationResult create()
            {
                std::error_code error;
                std::filesystem::create_directories(m_destination.parent_path(), error);
                if (error) return failure("Failed to create package parent", error);

                static std::atomic<unsigned long long> sequence{0};
                const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
                for (unsigned attempt = 0; attempt < 128; ++attempt)
                {
                    auto candidate = m_destination.parent_path() /
                        (".wow-export-" + std::to_string(stamp) + "-" +
                         std::to_string(sequence.fetch_add(1, std::memory_order_relaxed)));
                    if (candidate == m_destination) continue;
                    if (std::filesystem::create_directory(candidate, error))
                    {
                        m_directory = std::move(candidate);
                        return ValidationResult::success();
                    }
                    if (error && error != std::errc::file_exists)
                        return failure("Failed to create package staging directory", error);
                    error.clear();
                }
                return failure("Failed to reserve package staging directory",
                    std::make_error_code(std::errc::file_exists));
            }

            [[nodiscard]] const Path& directory() const noexcept { return m_directory; }

            [[nodiscard]] core::Error discard(core::Error original)
            {
                if (m_directory.empty()) return original;
                std::error_code error;
                std::filesystem::remove_all(m_directory, error);
                if (!error) m_directory.clear();
                else original.message += "; failed to clean staging directory: " +
                    m_directory.string() + " (" + error.message() + ")";
                return original;
            }

            [[nodiscard]] ValidationResult publish()
            {
                std::error_code error;
                const auto status = std::filesystem::symlink_status(m_destination, error);
                if (error && error != std::errc::no_such_file_or_directory)
                    return failure("Failed to inspect package destination", error);
                error.clear();
                bool removedEmptyDirectory = false;
                if (std::filesystem::exists(status))
                {
                    if (!std::filesystem::is_directory(status) ||
                        !std::filesystem::is_empty(m_destination, error) || error)
                        return failure("Package destination changed during export",
                            error ? error : std::make_error_code(std::errc::directory_not_empty));
                    removedEmptyDirectory = std::filesystem::remove(m_destination, error);
                    if (!removedEmptyDirectory || error)
                        return failure("Failed to remove empty package destination",
                            error ? error : std::make_error_code(std::errc::no_such_file_or_directory));
                }
                std::filesystem::rename(m_directory, m_destination, error);
                if (error)
                {
                    auto result = failure("Failed to publish OBJ package", error);
                    if (removedEmptyDirectory)
                    {
                        std::error_code restoreError;
                        std::filesystem::create_directory(m_destination, restoreError);
                        if (restoreError)
                        {
                            auto detail = std::move(result).error();
                            detail.message += "; failed to restore empty destination: " + restoreError.message();
                            return ValidationResult::failure(std::move(detail));
                        }
                    }
                    return result;
                }
                m_directory.clear();
                return ValidationResult::success();
            }

        private:
            static ValidationResult failure(std::string_view message, const std::error_code& error)
            {
                return ValidationResult::failure({core::ErrorCode::FileWriteFailed,
                    std::string(message) + ": " + error.message(), std::nullopt});
            }
            Path m_destination;
            Path m_directory;
        };

        ValidationResult validateSerialization(
            const assets::ModelAsset& model,
            const formats::obj::ObjMaterialMapping& mapping,
            const PackagePaths& paths,
            const formats::obj::ObjWriteOptions& options)
        {
            {
                auto result =
                    formats::obj::ObjWriter::validate(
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
                auto result =
                    formats::obj::MtlWriter::validate(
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

        PackageStage stage(paths.value().directory);
        auto created = stage.create();
        if (!created)
            return ExportResult::failure(std::move(created).error());

        const auto fail = [&stage](core::Error error, std::string_view operation)
        {
            return ExportResult::failure(stage.discard(withContext(std::move(error), operation)));
        };

        // All writes target the private staging directory. The OBJ entry point
        // remains the last serialized file; publication happens only on success.
        auto textures = ObjTextureExporter::exportTextures(mapping.value(), context, stage.directory());
        if (!textures)
            return fail(std::move(textures).error(), "texture export");

        auto mtl = formats::obj::MtlWriter::write(
            stage.directory() / paths.value().mtlPath.filename(), mapping.value());
        if (!mtl)
            return fail(std::move(mtl).error(), "MTL writing");

        auto obj = formats::obj::ObjWriter::write(
            stage.directory() / paths.value().objPath.filename(), model, mapping.value(),
            paths.value().materialLibrary, options.geometryOptions);
        if (!obj)
            return fail(std::move(obj).error(), "OBJ writing");

        // Reports describe the published destination, never temporary paths.
        for (auto& texture : textures.value().textures)
            texture.outputPath = io::normalizeLexicalPath(paths.value().directory /
                texture.outputPath.lexically_relative(stage.directory()));

        auto published = stage.publish();
        if (!published)
            return fail(std::move(published).error(), "package publication");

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