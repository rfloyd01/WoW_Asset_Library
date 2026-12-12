#pragma once

#include <cstddef>
#include <cstdint>

namespace wow::rendering::m2
{
    inline constexpr std::size_t
        M2PixelTextureSlotCount = 4;

    inline constexpr std::size_t
        M2TextureWeightSlotCount = 3;

    struct M2ShaderDependencies
    {
        std::uint8_t textureRgbMask = 0;
        std::uint8_t textureAlphaMask = 0;
        std::uint8_t textureWeightMask = 0;

        [[nodiscard]]
        constexpr std::uint8_t textureMask() const noexcept
        {
            return static_cast<std::uint8_t>(
                textureRgbMask | textureAlphaMask);
        }

        [[nodiscard]]
        constexpr bool usesTextureRgb(
            std::size_t slot) const noexcept
        {
            return slot < M2PixelTextureSlotCount &&
                (textureRgbMask & (1u << slot)) != 0;
        }

        [[nodiscard]]
        constexpr bool usesTextureAlpha(
            std::size_t slot) const noexcept
        {
            return slot < M2PixelTextureSlotCount &&
                (textureAlphaMask & (1u << slot)) != 0;
        }

        [[nodiscard]]
        constexpr bool usesTexture(
            std::size_t slot) const noexcept
        {
            return usesTextureRgb(slot) ||
                usesTextureAlpha(slot);
        }

        [[nodiscard]]
        constexpr bool usesTextureWeight(
            std::size_t slot) const noexcept
        {
            return slot < M2TextureWeightSlotCount &&
                (textureWeightMask & (1u << slot)) != 0;
        }

        [[nodiscard]]
        constexpr bool empty() const noexcept
        {
            return textureRgbMask == 0 &&
                textureAlphaMask == 0 &&
                textureWeightMask == 0;
        }

        [[nodiscard]]
        constexpr bool isValid() const noexcept
        {
            return (textureRgbMask & 0xF0u) == 0 &&
                (textureAlphaMask & 0xF0u) == 0 &&
                (textureWeightMask & 0xF8u) == 0;
        }

        [[nodiscard]]
        constexpr M2ShaderDependencies combinedWith(
            const M2ShaderDependencies& other) const noexcept
        {
            return
            {
                static_cast<std::uint8_t>(
                    textureRgbMask | other.textureRgbMask),

                static_cast<std::uint8_t>(
                    textureAlphaMask | other.textureAlphaMask),

                static_cast<std::uint8_t>(
                    textureWeightMask | other.textureWeightMask)
            };
        }

        constexpr bool operator==(
            const M2ShaderDependencies&) const noexcept =
            default;
    };
}