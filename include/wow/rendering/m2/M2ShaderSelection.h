#pragma once

#include <cstdint>

#include "wow/rendering/m2/M2VertexShader.h"
#include "wow/rendering/m2/M2PixelShader.h"

namespace wow::rendering::m2
{
    inline constexpr std::uint16_t M2ShaderTableFlag =
        0x8000;

    inline constexpr std::uint16_t M2ShaderTableIndexMask =
        0x7FFF;

    struct M2ShaderSelection
    {
        std::uint16_t nativeShaderId = 0;
        std::uint16_t textureCount = 0;

        M2VertexShader vertexShader =
            M2VertexShader::Unknown;

        M2PixelShader pixelShader =
            M2PixelShader::Unknown;

        [[nodiscard]]
        constexpr bool isTableEncoded() const noexcept
        {
            return (nativeShaderId & M2ShaderTableFlag) != 0;
        }

        [[nodiscard]]
        constexpr bool isBitEncoded() const noexcept
        {
            return !isTableEncoded();
        }

        [[nodiscard]]
        constexpr bool hasKnownVertexShader() const noexcept
        {
            return static_cast<std::uint8_t>(vertexShader) <=
                static_cast<std::uint8_t>(
                    M2VertexShader::BW_Diffuse_T1_T2);
        }

        [[nodiscard]]
        constexpr bool hasKnownPixelShader() const noexcept
        {
            return static_cast<std::uint8_t>(pixelShader) <=
                static_cast<std::uint8_t>(
                    M2PixelShader::Combiners_Mod_Mod_Depth);
        }

        [[nodiscard]]
        constexpr bool isRecognized() const noexcept
        {
            return hasKnownVertexShader() &&
                hasKnownPixelShader();
        }

        constexpr bool operator==(
            const M2ShaderSelection&) const noexcept = default;
    };
}