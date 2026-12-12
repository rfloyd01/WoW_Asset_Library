#include "wow/loaders/WowExportModelLoader.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>

#include "wow/core/Error.h"
#include "wow/resource_management/FilesystemResourceProvider.h"

#include "wow/formats/m2/M2Container.h"
#include "wow/formats/m2/M2Container.h"
#include "wow/formats/m2/M2Header.h"
#include "wow/formats/m2/M2Header.h"

#include "wow/loaders/M2ModelLoader.h"

#include "wow/resource_management/WowExportManifestLoader.h"
#include "wow/resource_management/WowExportResourceReference.h"

namespace wow::loaders
{
    namespace
    {
        using LoadResult = core::Result<WowExportLoadedModel>;
        using SkinIdResult = core::Result<std::uint32_t>;
        using ResourceReference = resource_management::WowExportResourceReference;

        bool containsResource(
            std::span<const ResourceReference> resources,
            std::uint32_t fileDataId)
        {
            return std::any_of(
                resources.begin(),
                resources.end(),
                [fileDataId](
                    const ResourceReference& resource)
                {
                    return assets::sameResourceKey(resource.fileDataId, {}, fileDataId, {});
                });
        }

        SkinIdResult selectPrimarySkin(
            const formats::m2::M2Container& container,
            const formats::m2::M2Header& header,
            const resource_management::WowExportManifest& manifest)
        {
            if (header.skinProfileCount == 0)
            {
                return SkinIdResult::failure({
                    core::ErrorCode::InvalidData,
                    "M2 contains no regular skin profiles.",
                    std::nullopt
                    });
            }

            const auto skinIds =
                container.skinFileIds();

            if (skinIds.empty())
            {
                return SkinIdResult::failure({
                    core::ErrorCode::UnsupportedFormat,
                    "M2 contains no SFID references.",
                    std::nullopt
                    });
            }

            if (skinIds.size() <
                header.skinProfileCount)
            {
                return SkinIdResult::failure({
                    core::ErrorCode::InvalidData,
                    "SFID count is smaller than the "
                    "regular skin profile count.",
                    std::nullopt
                    });
            }

            const auto primaryId =
                skinIds.front();

            if (primaryId == 0)
            {
                return SkinIdResult::failure({
                    core::ErrorCode::InvalidData,
                    "Primary SKIN FileDataID is zero.",
                    std::nullopt
                    });
            }

            if (!containsResource(
                manifest.skins,
                primaryId))
            {
                return SkinIdResult::failure({
                    core::ErrorCode::InvalidData,
                    "Primary SKIN FileDataID " +
                        std::to_string(primaryId) +
                        " is absent from manifest skins.",
                    std::nullopt
                    });
            }

            return SkinIdResult::success(primaryId);
        }

        core::Result<void> validateTextureDependencies(
            const formats::m2::M2Container& container,
            const resource_management::WowExportManifest& manifest)
        {
            const auto textureIds =
                container.textureFileIds();

            for (std::size_t i = 0;
                i < textureIds.size();
                ++i)
            {
                const auto fileDataId =
                    textureIds[i];

                // Zero is not a physical resource identity.
                // Preserve unresolved native texture slots.

                if (fileDataId == 0)
                {
                    continue;
                }

                if (!containsResource(
                    manifest.textures,
                    fileDataId))
                {
                    return core::Result<void>::failure({
                        core::ErrorCode::InvalidData,
                        "Native TXID[" +
                            std::to_string(i) +
                            "] FileDataID " +
                            std::to_string(fileDataId) +
                            " is absent from manifest textures.",
                        std::nullopt
                        });
                }
            }

            return core::Result<void>::success();
        }
    }

    core::Result<WowExportLoadedModel>
        WowExportModelLoader::load(
            const std::filesystem::path& m2Path,
            const std::filesystem::path& manifestPath,
            const std::filesystem::path& exportRoot,
            std::shared_ptr<resource_management::AssetResourceIndex> resourceIndex)
    {
        if (m2Path.empty())
        {
            return LoadResult::failure({
                core::ErrorCode::InvalidArgument,
                "M2 path is empty.",
                std::nullopt
                });
        }

        auto manifest =
            resource_management::WowExportManifestLoader::load(
                manifestPath,
                exportRoot);

        if (!manifest)
        {
            return LoadResult::failure(core::withContext(std::move(manifest).error(), "Model loading [manifest loading]"));
        }

        if (!resourceIndex)
            resourceIndex = std::make_shared<resource_management::AssetResourceIndex>();
        resource_management::FilesystemResourceProvider provider(resourceIndex);

        auto registration =
            resource_management::WowExportManifestLoader::
            registerResources(
                manifest.value(),
                *resourceIndex, m2Path);

        if (!registration)
        {
            return LoadResult::failure(core::withContext(std::move(registration).error(), "Model loading [resource registration]"));
        }

        auto m2File = provider.read({resourceIndex->dataset(), manifest.value().fileDataId, {}});

        if (!m2File)
        {
            return LoadResult::failure(core::withContext(std::move(m2File).error(), "Model loading [M2 file loading]"));
        }

        auto container = formats::m2::M2ContainerParser::parseOwned(
            std::move(m2File).value().releaseData());

        if (!container)
        {
            return LoadResult::failure(core::withContext(
                std::move(container).error(), "Model loading [M2 container parsing]"));
        }

        auto header = formats::m2::M2HeaderParser::parse(
            container.value().modelData());

        if (!header)
        {
            return LoadResult::failure(core::withContext(
                core::rebaseError(std::move(header).error(), container.value().modelOffset()), "Model loading [M2 header parsing]"));
        }

        auto primarySkin = selectPrimarySkin(
            container.value(), header.value(), manifest.value());

        if (!primarySkin)
        {
            return LoadResult::failure(core::withContext(
                std::move(primarySkin).error(), "Model loading [primary SKIN selection]"));
        }

        auto textures = validateTextureDependencies(
            container.value(), manifest.value());

        if (!textures)
        {
            return LoadResult::failure(core::withContext(
                std::move(textures).error(), "Model loading [texture dependency validation]"));
        }

        auto skinPath = resourceIndex->resolve(primarySkin.value());

        if (!skinPath)
        {
            return LoadResult::failure(core::withContext(std::move(skinPath).error(), "Model loading [primary SKIN resolution]"));
        }

        auto skinFile = provider.read({resourceIndex->dataset(), primarySkin.value(), {}});

        if (!skinFile)
        {
            return LoadResult::failure(core::withContext(std::move(skinFile).error(), "Model loading [SKIN file loading]"));
        }

        auto resolvedModel =
            M2ModelLoader::loadParsed(
                container.value(),
                header.value(),
                skinFile.value().data());

        if (!resolvedModel)
        {
            return LoadResult::failure(core::withContext(std::move(resolvedModel).error(), "Model loading [model assembly]"));
        }

        return LoadResult::success({
            std::move(resolvedModel).value(),
            std::move(manifest).value(),
            std::move(resourceIndex),
            m2Path,
            std::move(skinPath).value(),
            primarySkin.value()
            });
    }
}