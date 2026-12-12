#pragma once

#include <cstddef>
#include <cstdint>

namespace wow::assets
{
    struct RenderBatch
    {
        std::uint32_t sectionIndex = 0;

        std::size_t materialIndex = 0;

        // Source-independent rendering metadata; unknown resolution is conservative.
        std::uint16_t materialLayer = 0;
        bool renderingMetadataResolved = false;

        [[nodiscard]]
        bool referencesValidMaterial(std::size_t count) const noexcept
        {
            return materialIndex < count;
        }

        [[nodiscard]]
        bool referencesValidSection(
            std::size_t sectionCount) const noexcept
        {
            return sectionIndex < sectionCount;
        }

        bool operator==(const RenderBatch&) const = default;
    };
}