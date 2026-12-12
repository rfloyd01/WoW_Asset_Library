#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <vector>

#include "wow/sources/wowexport/WowExportResourceReference.h"

namespace wow::resource_management
{
    struct WowExportManifest
    {
        std::uint32_t fileDataId = 0;

        std::filesystem::path manifestPath;

        std::vector<WowExportResourceReference>
            textures;

        std::vector<WowExportResourceReference>
            skins;

        std::vector<WowExportResourceReference>
            lodSkins;

        [[nodiscard]]
        std::size_t textureCount() const noexcept
        {
            return textures.size();
        }

        [[nodiscard]]
        std::size_t skinCount() const noexcept
        {
            return skins.size();
        }

        [[nodiscard]]
        std::size_t lodSkinCount() const noexcept
        {
            return lodSkins.size();
        }

        [[nodiscard]]
        std::size_t resourceCount() const noexcept
        {
            return textureCount() +
                skinCount() +
                lodSkinCount();
        }

        bool operator==(
            const WowExportManifest&) const = default;
    };
}
namespace wow::sources::wowexport
{
    using WowExportManifest = resource_management::WowExportManifest;
}
