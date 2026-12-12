#pragma once

#include <filesystem>

#include "wow/core/Result.h"
#include "wow/sources/wowexport/WowExportLoadedModel.h"

namespace wow::loaders { class AssetLoadingContext; }

namespace wow::sources::wowexport
{
    class WowExportModelLoader
    {
    public:

        [[nodiscard]]
        static core::Result<WowExportLoadedModel> load(
            const std::filesystem::path& m2Path,
            const std::filesystem::path& manifestPath,
            const std::filesystem::path& exportRoot,
            std::shared_ptr<resource_management::AssetResourceIndex> resourceIndex = {});

        [[nodiscard]] static core::Result<WowExportLoadedModel> load(
            const std::filesystem::path& m2Path, const std::filesystem::path& manifestPath,
            const std::filesystem::path& exportRoot, loaders::AssetLoadingContext& context);
        [[nodiscard]] static core::Result<WowExportLoadedAsset> loadAsset(
            const std::filesystem::path& m2Path, const std::filesystem::path& manifestPath,
            const std::filesystem::path& exportRoot, loaders::AssetLoadingContext& context);
        [[nodiscard]] static core::Result<WowExportLoadedAsset> loadAssetManifest(
            const std::filesystem::path& m2Path, WowExportManifest manifest,
            loaders::AssetLoadingContext& context);
        // Manifest already parsed by the source cache; preserves provenance.
        [[nodiscard]] static core::Result<WowExportLoadedModel> loadManifest(
            const std::filesystem::path& m2Path,
            WowExportManifest manifest,
            loaders::AssetLoadingContext& context);
    };
}
