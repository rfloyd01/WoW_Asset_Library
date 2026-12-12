#pragma once

#include <filesystem>
#include <string_view>

#include "wow/core/Result.h"
#include "wow/resource_management/AssetResourceIndex.h"
#include "wow/sources/wowexport/WowExportManifest.h"

namespace wow::sources::wowexport
{
    class WowExportManifestLoader
    {
    public:
        [[nodiscard]]
        static core::Result<WowExportManifest> parse(
            std::string_view json,
            const std::filesystem::path& manifestPath,
            const std::filesystem::path& exportRoot);

        [[nodiscard]]
        static core::Result<WowExportManifest> load(
            const std::filesystem::path& manifestPath,
            const std::filesystem::path& exportRoot);

        [[nodiscard]]
        static core::Result<void> registerResources(
            const WowExportManifest& manifest,
            resource_management::AssetResourceIndex& index,
            const std::filesystem::path& primaryModelPath = {});
    };
}
