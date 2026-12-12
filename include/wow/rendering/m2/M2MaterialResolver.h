#pragma once

#include <cstdint>

#include "wow/assets/MaterialState.h"
#include "wow/formats/m2/M2Material.h"

namespace wow::rendering::m2
{
    inline constexpr std::uint16_t M2MaterialFlagUnlit =
        0x0001;

    inline constexpr std::uint16_t M2MaterialFlagTwoSided =
        0x0004;

    inline constexpr std::uint16_t M2MaterialFlagDisableDepthTest =
        0x0008;

    inline constexpr std::uint16_t M2MaterialFlagDisableDepthWrite =
        0x0010;

    inline constexpr std::uint16_t M2KnownMaterialFlags =
        M2MaterialFlagUnlit |
        M2MaterialFlagTwoSided |
        M2MaterialFlagDisableDepthTest |
        M2MaterialFlagDisableDepthWrite;

    struct ResolvedM2Material
    {
        assets::MaterialState state;

        formats::m2::M2Material nativeMaterial;

        std::uint16_t unknownFlags = 0;

        [[nodiscard]]
        constexpr bool hasUnknownFlags() const noexcept
        {
            return unknownFlags != 0;
        }

        [[nodiscard]]
        constexpr bool isFullyResolved() const noexcept
        {
            return state.hasKnownBlendMode() &&
                !hasUnknownFlags();
        }

        constexpr bool operator==(
            const ResolvedM2Material&) const noexcept = default;
    };

    class M2MaterialResolver
    {
    public:
        [[nodiscard]]
        static ResolvedM2Material resolve(
            const formats::m2::M2Material& material) noexcept;
    };
}