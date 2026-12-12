#include "wow/sources/wowexport/WowExportModelLoader.h"

#include "wow/sources/wowexport/ManifestDependencies.h"
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>

#include "wow/core/Error.h"
#include "wow/loaders/AssetLoadingContext.h"

#include "wow/formats/m2/M2Container.h"
#include "wow/formats/m2/M2Header.h"

#include "wow/loaders/M2ModelLoader.h"
#include "wow/loaders/M2Dependencies.h"

#include "wow/sources/wowexport/WowExportManifestLoader.h"
#include "wow/sources/wowexport/WowExportResourceReference.h"

namespace wow::loaders
{
    namespace
    {
        using LoadResult = core::Result<WowExportLoadedModel>;
        using SkinIdResult = core::Result<std::uint32_t>;
        using sources::wowexport::ManifestDependencies;
        using sources::wowexport::DependencyCategory;

        SkinIdResult selectManifestPrimarySkin(
            const formats::m2::M2Container& container,
            const formats::m2::M2Header& header,
            const ManifestDependencies& dependencies)
        {
            auto selected = selectPrimarySkin(container, header);
            if (!selected) return selected;
            const auto primaryId = selected.value();
            if (!dependencies.contains(DependencyCategory::PrimarySkin, primaryId))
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
            const ManifestDependencies& dependencies)
        {
            for (const auto& dependency : discoverTextureDependencies(container))
            {
                const auto i = dependency.slot;
                const auto fileDataId = dependency.fileDataId;

                if (!dependencies.contains(DependencyCategory::Texture, fileDataId))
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
        AssetLoadingContext context(std::move(resourceIndex));
        return load(m2Path, manifestPath, exportRoot, context);
    }

    core::Result<WowExportLoadedModel> WowExportModelLoader::load(
        const std::filesystem::path& m2Path, const std::filesystem::path& manifestPath,
        const std::filesystem::path& exportRoot, AssetLoadingContext& context)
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


        return loadManifest(m2Path, std::move(manifest).value(), context);
    }

    core::Result<WowExportLoadedModel> WowExportModelLoader::loadManifest(
        const std::filesystem::path& m2Path,
        resource_management::WowExportManifest manifest, AssetLoadingContext& context)
    {
        auto resourceIndex = context.index();
        const auto& provider = *context.provider();
        if (m2Path.empty())
            return LoadResult::failure({core::ErrorCode::InvalidArgument, "M2 path is empty.", std::nullopt});
        auto registration =
            resource_management::WowExportManifestLoader::
            registerResources(
                manifest,
                *resourceIndex, m2Path);

        if (!registration)
        {
            return LoadResult::failure(core::withContext(std::move(registration).error(), "Model loading [resource registration]"));
        }

        auto m2File = provider.read({resourceIndex->dataset(), manifest.fileDataId, {}});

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

        const ManifestDependencies dependencies(manifest);
        auto primarySkin = selectManifestPrimarySkin(
            container.value(), header.value(), dependencies);

        if (!primarySkin)
        {
            return LoadResult::failure(core::withContext(
                std::move(primarySkin).error(), "Model loading [primary SKIN selection]"));
        }

        auto textures = validateTextureDependencies(
            container.value(), dependencies);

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
            std::move(manifest),
            std::move(resourceIndex),
            m2Path,
            std::move(skinPath).value(),
            primarySkin.value()
            });
    }
}