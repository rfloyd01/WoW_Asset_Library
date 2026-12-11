#pragma once

#include <cstddef>
#include <cstdint>

#include "wow/assets/Material.h"

namespace wow::assets
{
    // Assembly input with owned material; not stored in ModelAsset.
    struct RenderBatchDraft
    {
        std::uint32_t sectionIndex = 0;

        Material material{};

        [[nodiscard]]
        std::size_t textureBindingCount() const noexcept
        {
            return material.textureBindingCount();
        }

        [[nodiscard]]
        bool hasTextureBindings() const noexcept
        {
            return material.hasTextureBindings();
        }

        [[nodiscard]]
        bool referencesValidSection(
            std::size_t sectionCount) const noexcept
        {
            return sectionIndex < sectionCount;
        }

        bool operator==(const RenderBatchDraft&) const = default;
    };
}