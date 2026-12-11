#pragma once

#include <cstdint>

namespace wow::assets
{
    enum class TextureAddressMode : std::uint8_t
    {
        Clamp,
        Repeat
    };

    struct TextureSamplerState
    {
        TextureAddressMode addressU = TextureAddressMode::Clamp;
        TextureAddressMode addressV = TextureAddressMode::Clamp;

        constexpr bool operator==(const TextureSamplerState&) const noexcept = default;
    };
}