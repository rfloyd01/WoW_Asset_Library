#include "wow/exporters/ObjTextureExporter.h"

#include <algorithm>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>
#include <unordered_set>
#include <utility>
#include <vector>

#include "wow/core/Error.h"
#include "wow/io/PathUtils.h"
#include "wow/formats/tga/TgaWriter.h"
#include "wow/loaders/AssetLoadingContext.h"

namespace wow::exporters
{
    namespace
    {
        using Path = std::filesystem::path;

        using ExportResult =
            core::Result<ObjTextureExportReport>;

        struct PlannedTexture
        {
            std::uint32_t fileDataId = 0;

            Path sourcePath;
            Path outputPath;
        };

        using ExportPlan =
            std::vector<PlannedTexture>;

        using PlanResult =
            core::Result<ExportPlan>;

        using TextureResult =
            core::Result<ObjExportedTexture>;

        core::Error withTextureContext(core::Error error, std::uint32_t fileDataId, std::string_view operation)
        {
            return core::withContext(std::move(error), "Texture FileDataID " + std::to_string(fileDataId) + " [" + std::string(operation) + "]");
        }

        bool isSafePathCharacter(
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
                character == '-' ||
                character == '.';
        }

        bool isSafeTexturePath(
            std::string_view path)
        {
            if (path.empty())
            {
                return false;
            }

            std::size_t start = 0;

            while (start < path.size())
            {
                const auto separator =
                    path.find('/', start);

                const auto component =
                    path.substr(
                        start,
                        separator == std::string_view::npos
                        ? std::string_view::npos
                        : separator - start);

                if (component.empty() ||
                    component == "." ||
                    component == ".." ||
                    component.front() == '-' ||
                    component.back() == '.')
                {
                    return false;
                }

                if (!std::all_of(
                    component.begin(),
                    component.end(),
                    isSafePathCharacter))
                {
                    return false;
                }

                if (separator ==
                    std::string_view::npos)
                {
                    break;
                }

                start = separator + 1;

                if (start == path.size())
                {
                    return false;
                }
            }

            return Path{ path }.extension() == ".tga";
        }

        std::string destinationKey(
            std::string path)
        {
            for (auto& character : path)
            {
                if (character >= 'A' &&
                    character <= 'Z')
                {
                    character =
                        static_cast<char>(
                            character - 'A' + 'a');
                }
            }

            return path;
        }

        bool destinationsConflict(
            std::string_view first,
            std::string_view second)
        {
            if (first == second)
            {
                return true;
            }

            const auto isParent =
                [](std::string_view parent,
                    std::string_view child)
                {
                    return
                        child.size() > parent.size() &&
                        child.starts_with(parent) &&
                        child[parent.size()] == '/';
                };

            return
                isParent(first, second) ||
                isParent(second, first);
        }

        PlanResult buildExportPlan(
            const formats::obj::ObjMaterialMapping& mapping,
            const resource_management::AssetResourceIndex& index,
            const Path& outputDirectory)
        {
            if (outputDirectory.empty())
            {
                return PlanResult::failure({
                    core::ErrorCode::InvalidArgument,
                    "Texture output directory is empty.",
                    std::nullopt
                    });
            }

            std::error_code error;

            auto root =
                io::normalizeAbsolutePath(
                    outputDirectory,
                    error);

            if (error)
            {
                return PlanResult::failure({
                    core::ErrorCode::InvalidArgument,
                    "Failed to normalize texture output directory.",
                    std::nullopt
                    });
            }

            ExportPlan plan;

            plan.reserve(mapping.textures.size());

            std::unordered_set<std::uint32_t>
                registeredIds;

            registeredIds.reserve(
                mapping.textures.size());

            std::vector<std::string>
                destinations;

            destinations.reserve(
                mapping.textures.size());

            for (const auto& texture : mapping.textures)
            {
                if (!texture.reference.hasFileDataId())
                {
                    return PlanResult::failure({
                        core::ErrorCode::UnsupportedFormat,
                        "Texture export requires a valid FileDataID.",
                        std::nullopt
                        });
                }

                const auto fileDataId =
                    texture.reference.fileDataId.value();

                if (!registeredIds.insert(
                    fileDataId).second)
                {
                    return PlanResult::failure({
                        core::ErrorCode::InvalidData,
                        "Duplicate texture resource FileDataID: " +
                            std::to_string(fileDataId),
                        std::nullopt
                        });
                }

                if (!isSafeTexturePath(
                    texture.relativePath))
                {
                    return PlanResult::failure({
                        core::ErrorCode::InvalidData,
                        "Invalid texture output path: " +
                            texture.relativePath,
                        std::nullopt
                        });
                }

                auto key =
                    destinationKey(
                        texture.relativePath);

                for (const auto& previous : destinations)
                {
                    if (destinationsConflict(
                        previous,
                        key))
                    {
                        return PlanResult::failure({
                            core::ErrorCode::InvalidData,
                            "Conflicting texture output path: " +
                                texture.relativePath,
                            std::nullopt
                            });
                    }
                }

                destinations.push_back(
                    std::move(key));

                auto source =
                    index.resolve(fileDataId);

                if (!source)
                {
                    return PlanResult::failure(
                        withTextureContext(
                            std::move(source).error(),
                            fileDataId,
                            "resource resolution"));
                }

                auto destination =
                    io::normalizeLexicalPath(root / texture.relativePath);

                plan.push_back({
                    fileDataId,
                    std::move(source.value()),
                    std::move(destination)
                    });
            }

            // Ensure no planned output aliases a registered
            // source used by this export.
            for (const auto& destination : plan)
            {
                for (const auto& source : plan)
                {
                    if (destination.outputPath ==
                        source.sourcePath)
                    {
                        return PlanResult::failure({
                            core::ErrorCode::InvalidData,
                            "Texture output would overwrite "
                            "an input resource.",
                            std::nullopt
                            });
                    }
                }
            }

            return PlanResult::success(std::move(plan));
        }

        core::Result<void> validateOutputPaths(
            const ExportPlan& plan)
        {
            for (const auto& texture : plan)
            {
                std::error_code error;

                const auto status =
                    std::filesystem::status(
                        texture.outputPath,
                        error);

                if (error &&
                    error !=
                    std::errc::no_such_file_or_directory)
                {
                    return core::Result<void>::failure({
                        core::ErrorCode::FileWriteFailed,
                        "Failed to inspect output path: " +
                            texture.outputPath.string() +
                            " (" + error.message() + ")",
                        std::nullopt
                        });
                }

                if (std::filesystem::exists(status) &&
                    !std::filesystem::is_regular_file(status))
                {
                    return core::Result<void>::failure({
                        core::ErrorCode::FileWriteFailed,
                        "Texture destination is not a regular file: " +
                            texture.outputPath.string(),
                        std::nullopt
                        });
                }

                auto parent =
                    texture.outputPath.parent_path();

                while (!parent.empty())
                {
                    error.clear();

                    const auto parentStatus =
                        std::filesystem::status(
                            parent,
                            error);

                    if (error &&
                        error !=
                        std::errc::no_such_file_or_directory)
                    {
                        return core::Result<void>::failure({
                            core::ErrorCode::FileWriteFailed,
                            "Failed to inspect output directory: " +
                                parent.string() +
                                " (" + error.message() + ")",
                            std::nullopt
                            });
                    }

                    if (std::filesystem::exists(
                        parentStatus))
                    {
                        if (!std::filesystem::is_directory(
                            parentStatus))
                        {
                            return core::Result<void>::failure({
                                core::ErrorCode::FileWriteFailed,
                                "Output directory conflicts "
                                "with an existing file: " +
                                    parent.string(),
                                std::nullopt
                                });
                        }

                        break;
                    }

                    const auto next =
                        parent.parent_path();

                    if (next == parent)
                    {
                        break;
                    }

                    parent = next;
                }
            }

            return core::Result<void>::success();
        }

        TextureResult exportTexture(
            const PlannedTexture& texture,
            loaders::AssetLoadingContext& context)
        {
            const assets::ResourceIdentity identity{
                context.index()->dataset(),
                texture.fileDataId,
                {}
            };

            auto loaded =
                context.textures().load(
                    identity,
                    loaders::TextureMipPolicy::BaseMipOnly);

            if (!loaded)
            {
                return TextureResult::failure(
                    withTextureContext(
                        std::move(loaded).error(),
                        texture.fileDataId,
                        "texture loading"));
            }

            const auto& asset = *loaded.value();

            if (asset.mipmaps().empty() ||
                !asset.sourceBytes().has_value())
            {
                return TextureResult::failure(
                    withTextureContext(
                        {
                            core::ErrorCode::InvalidData,
                            "Loaded texture is missing required export data.",
                            std::nullopt
                        },
                        texture.fileDataId,
                        "texture loading"));
            }

            const auto& image = asset.mipmaps().front();

            std::error_code error;

            std::filesystem::create_directories(
                texture.outputPath.parent_path(),
                error);

            if (error)
            {
                return TextureResult::failure({
                    core::ErrorCode::FileWriteFailed,
                    "Texture FileDataID " +
                        std::to_string(texture.fileDataId) +
                        ": Failed to create output directory: " +
                        texture.outputPath.parent_path().string() +
                        " (" + error.message() + ")",
                    std::nullopt
                    });
            }

            auto written =
                formats::tga::TgaWriter::write(
                    image,
                    texture.outputPath);

            if (!written)
            {
                return TextureResult::failure(
                    withTextureContext(
                        std::move(written).error(),
                        texture.fileDataId,
                        "TGA writing"));
            }

            return TextureResult::success({
                texture.fileDataId,
                texture.sourcePath,
                texture.outputPath,
                image.width(),
                image.height(),
                *asset.sourceBytes(),
                image.dataSize()
                });
        }

    }

    core::Result<ObjTextureExportReport>
        ObjTextureExporter::exportTextures(
            const formats::obj::ObjMaterialMapping& mapping,
            loaders::AssetLoadingContext& context,
            const std::filesystem::path& outputDirectory)
    {
        auto plan =
            buildExportPlan(
                mapping,
                *context.index(),
                outputDirectory);

        if (!plan)
        {
            return ExportResult::failure(
                std::move(plan).error());
        }

        auto validation =
            validateOutputPaths(
                plan.value());

        if (!validation)
        {
            return ExportResult::failure(
                std::move(validation).error());
        }

        ObjTextureExportReport report;

        report.textures.reserve(plan.value().size());

        for (const auto& texture : plan.value())
        {
            auto exported =
                exportTexture(texture, context);

            if (!exported)
            {
                return ExportResult::failure(
                    std::move(exported).error());
            }

            report.textures.push_back(
                std::move(exported.value()));
        }

        return ExportResult::success(
            std::move(report));
    }


    core::Result<ObjTextureExportReport>
        ObjTextureExporter::exportTextures(
            const formats::obj::ObjMaterialMapping& mapping,
            const resource_management::AssetResourceIndex& index,
            const std::filesystem::path& outputDirectory)
    {
        auto ownedIndex =
            std::make_shared<
            resource_management::AssetResourceIndex>(
                index);

        loaders::AssetLoadingContext context(
            std::move(ownedIndex));

        return exportTextures(
            mapping,
            context,
            outputDirectory);
    }

}