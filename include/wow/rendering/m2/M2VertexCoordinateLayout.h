#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include "wow/assets/TextureCoordinateBinding.h"
#include "wow/rendering/m2/M2VertexShader.h"

namespace wow::rendering::m2
{
    inline constexpr std::size_t
        M2VertexCoordinateOutputCount = 3;

    struct M2VertexCoordinateLayout
    {
        M2VertexShader vertexShader =
            M2VertexShader::Unknown;

        std::array<
            assets::TextureCoordinateBinding,
            M2VertexCoordinateOutputCount> coordinates{};

        bool edgeFade = false;

        [[nodiscard]]
        constexpr bool hasKnownVertexShader() const noexcept
        {
            return static_cast<std::uint8_t>(vertexShader) <=
                static_cast<std::uint8_t>(
                    M2VertexShader::BW_Diffuse_T1_T2);
        }

        [[nodiscard]]
        constexpr bool hasKnownCoordinates() const noexcept
        {
            for (const auto& coordinate : coordinates)
            {
                if (!coordinate.hasKnownSource())
                {
                    return false;
                }
            }

            return true;
        }

        [[nodiscard]]
        constexpr bool isRecognized() const noexcept
        {
            return hasKnownVertexShader() &&
                hasKnownCoordinates();
        }

        [[nodiscard]]
        constexpr bool usesEnvironmentMapping() const noexcept
        {
            for (const auto& coordinate : coordinates)
            {
                if (coordinate.usesGeneratedCoordinates())
                {
                    return true;
                }
            }

            return false;
        }

        [[nodiscard]]
        constexpr bool usesTextureTransforms() const noexcept
        {
            for (const auto& coordinate : coordinates)
            {
                if (coordinate.usesTextureTransform())
                {
                    return true;
                }
            }

            return false;
        }

        constexpr bool operator==(
            const M2VertexCoordinateLayout&) const noexcept =
            default;
    };
}