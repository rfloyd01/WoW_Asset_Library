#include "wow/rendering/m2/M2PixelShaderTraitsResolver.h"

#include <array>
#include <cstddef>
#include <cstdint>

namespace wow::rendering::m2
{
    namespace
    {
        using PS = M2PixelShader;
        using Dependencies = M2ShaderDependencies;
        using Traits = M2PixelShaderTraits;

        constexpr std::uint8_t T1 = 0x01;
        constexpr std::uint8_t T2 = 0x02;
        constexpr std::uint8_t T3 = 0x04;
        constexpr std::uint8_t T4 = 0x08;

        constexpr std::uint8_t T12 = T1 | T2;
        constexpr std::uint8_t T13 = T1 | T3;
        constexpr std::uint8_t T23 = T2 | T3;
        constexpr std::uint8_t T123 = T1 | T2 | T3;
        constexpr std::uint8_t T1234 = T1 | T2 | T3 | T4;

        constexpr std::uint8_t W1 = 0x01;
        constexpr std::uint8_t W2 = 0x02;
        constexpr std::uint8_t W3 = 0x04;

        constexpr std::uint8_t W23 = W2 | W3;

        constexpr std::array<std::uint8_t, 4>
            DefaultCoordinates{ 0, 1, 2, 1 };

        constexpr std::array<std::uint8_t, 4>
            CrossfadeCoordinates{ 0, 0, 0, 1 };

        constexpr Dependencies deps(
            std::uint8_t rgb = 0,
            std::uint8_t alpha = 0,
            std::uint8_t weights = 0) noexcept
        {
            return { rgb, alpha, weights };
        }

        constexpr Traits makeTraits(
            PS shader,
            Dependencies diffuse,
            Dependencies discardAlpha = {},
            Dependencies specular = {},
            bool canDiscard = false,
            bool overrideCoordinates = false) noexcept
        {
            return
            {
                shader,

                overrideCoordinates
                    ? CrossfadeCoordinates
                    : DefaultCoordinates,

                diffuse,
                discardAlpha,
                specular,
                canDiscard
            };
        }


        constexpr std::array<Traits, M2PixelShaderCount>
            ShaderTraits
        { {
#define WOW_M2_SHADER(name, id, ...) makeTraits(PS::name, __VA_ARGS__),
#include "wow/rendering/m2/M2PixelShaderCatalog.inc"
#undef WOW_M2_SHADER
        } };

        constexpr bool validateShaderTraits() noexcept
        {
            for (std::size_t i = 0;
                i < ShaderTraits.size();
                ++i)
            {
                const auto& traits = ShaderTraits[i];

                if (static_cast<std::size_t>(
                    traits.pixelShader) != i)
                {
                    return false;
                }

                if (!traits.isRecognized())
                {
                    return false;
                }

                if (traits.canDiscard !=
                    traits.calculatesDiscardAlpha())
                {
                    return false;
                }
            }

            return true;
        }

        static_assert(
            validateShaderTraits(),
            "Invalid M2 pixel shader traits table");
    }

    M2PixelShaderTraits
        M2PixelShaderTraitsResolver::resolve(
            M2PixelShader shader) noexcept
    {
        const auto index =
            static_cast<std::size_t>(shader);

        if (index >= ShaderTraits.size())
        {
            M2PixelShaderTraits traits;

            traits.pixelShader = shader;

            return traits;
        }

        return ShaderTraits[index];
    }
}