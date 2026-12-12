#pragma once

#include <cstddef>
#include <cstdint>

#include "wow/rendering/m2/M2ShaderSelection.h"

namespace wow::rendering::m2
{
    inline constexpr std::size_t M2ShaderTableSize = 36;

    class M2ShaderResolver
    {
    public:
        [[nodiscard]]
        static M2ShaderSelection resolve(
            std::uint16_t textureCount,
            std::uint16_t shaderId) noexcept;
    };
}