#pragma once

#include <filesystem>

#include "wow/core/Result.h"
#include "wow/loaders/WowExportLoadedModel.h"

namespace wow::loaders
{
    class AssetLoadingContext;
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
            const std::filesystem::path& exportRoot, AssetLoadingContext& context);
    };
}