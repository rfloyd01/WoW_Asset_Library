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

        constexpr std::size_t PixelShaderCount =
            static_cast<std::size_t>(
                PS::Combiners_Mod_Mod_Depth) + 1;

        constexpr std::array<Traits, PixelShaderCount>
            ShaderTraits
        { {
                // 0
                makeTraits(
                    PS::Combiners_Opaque,
                    deps(T1)),

                    // 1
                    makeTraits(
                        PS::Combiners_Mod,
                        deps(T1),
                        deps(0, T1),
                        {},
                        true),

                    // 2
                    makeTraits(
                        PS::Combiners_Opaque_Mod,
                        deps(T12),
                        deps(0, T2),
                        {},
                        true),

                    // 3
                    makeTraits(
                        PS::Combiners_Opaque_Mod2x,
                        deps(T12),
                        deps(0, T2),
                        {},
                        true),

                    // 4
                    makeTraits(
                        PS::Combiners_Opaque_Mod2xNA,
                        deps(T12)),

                    // 5
                    makeTraits(
                        PS::Combiners_Opaque_Opaque,
                        deps(T12)),

                    // 6
                    makeTraits(
                        PS::Combiners_Mod_Mod,
                        deps(T12),
                        deps(0, T12),
                        {},
                        true),

                    // 7
                    makeTraits(
                        PS::Combiners_Mod_Mod2x,
                        deps(T12),
                        deps(0, T12),
                        {},
                        true),

                    // 8
                    makeTraits(
                        PS::Combiners_Mod_Add,
                        deps(T1),
                        deps(0, T12),
                        deps(T2),
                        true),

                    // 9
                    makeTraits(
                        PS::Combiners_Mod_Mod2xNA,
                        deps(T12),
                        deps(0, T1),
                        {},
                        true),

                    // 10
                    makeTraits(
                        PS::Combiners_Mod_AddNA,
                        deps(T1),
                        deps(0, T1),
                        deps(T2),
                        true),

                    // 11
                    makeTraits(
                        PS::Combiners_Mod_Opaque,
                        deps(T12),
                        deps(0, T1),
                        {},
                        true),

                    // 12
                    makeTraits(
                        PS::Combiners_Opaque_Mod2xNA_Alpha,
                        deps(T12, T1)),

                    // 13
                    makeTraits(
                        PS::Combiners_Opaque_AddAlpha,
                        deps(T1),
                        {},
                        deps(T2, T2)),

                    // 14
                    makeTraits(
                        PS::Combiners_Opaque_AddAlpha_Alpha,
                        deps(T1),
                        {},
                        deps(T2, T12)),

                    // 15
                    makeTraits(
                        PS::Combiners_Opaque_Mod2xNA_Alpha_Add,
                        deps(T12, T1),
                        {},
                        deps(T3, T3, W3)),

                    // 16
                    makeTraits(
                        PS::Combiners_Mod_AddAlpha,
                        deps(T1),
                        deps(0, T1),
                        deps(T2, T2),
                        true),

                    // 17
                    makeTraits(
                        PS::Combiners_Mod_AddAlpha_Alpha,
                        deps(T1),
                        deps(T2, T12),
                        deps(T2, T12),
                        true),

                    // 18
                    makeTraits(
                        PS::Combiners_Opaque_Alpha_Alpha,
                        deps(T12, T12)),

                    // 19
                    makeTraits(
                        PS::Combiners_Opaque_Mod2xNA_Alpha_3s,
                        deps(T123, T3)),

                    // 20
                    makeTraits(
                        PS::Combiners_Opaque_AddAlpha_Wgt,
                        deps(T1),
                        {},
                        deps(T2, T2, W2)),

                    // 21
                    makeTraits(
                        PS::Combiners_Mod_Add_Alpha,
                        deps(T1),
                        deps(0, T12),
                        deps(T2, T1),
                        true),

                    // 22
                    makeTraits(
                        PS::Combiners_Opaque_ModNA_Alpha,
                        deps(T12, T1)),

                    // 23
                    makeTraits(
                        PS::Combiners_Mod_AddAlpha_Wgt,
                        deps(T1),
                        deps(0, T1),
                        deps(T2, T2, W2),
                        true),

                    // 24
                    makeTraits(
                        PS::Combiners_Opaque_Mod_Add_Wgt,
                        deps(T12, T2),
                        {},
                        deps(T1, T1, W1)),

                    // 25
                    makeTraits(
                        PS::Combiners_Opaque_Mod2xNA_Alpha_UnshAlpha,
                        deps(T12, T13, W3),
                        {},
                        deps(T3, T3, W3)),

                    // 26
                    makeTraits(
                        PS::Combiners_Mod_Dual_Crossfade,
                        deps(T123, 0, W23),
                        deps(0, T123, W23),
                        {},
                        true,
                        true),

                    // 27
                    makeTraits(
                        PS::Combiners_Opaque_Mod2xNA_Alpha_Alpha,
                        deps(T123, T13),
                        {},
                        {},
                        false,
                        true),

                    // 28
                    makeTraits(
                        PS::Combiners_Mod_Masked_Dual_Crossfade,
                        deps(T123, 0, W23),
                        deps(0, T1234, W23),
                        {},
                        true,
                        true),

                    // 29
                    makeTraits(
                        PS::Combiners_Opaque_Alpha,
                        deps(T12, T2)),

                    // 30
                    makeTraits(
                        PS::Guild,
                        deps(T123, T23),
                        deps(0, T1),
                        {},
                        true),

                    // 31
                    makeTraits(
                        PS::Guild_NoBorder,
                        deps(T12, T2),
                        deps(0, T1),
                        {},
                        true),

                    // 32
                    makeTraits(
                        PS::Guild_Opaque,
                        deps(T123, T23)),

                    // 33
                    makeTraits(
                        PS::Combiners_Mod_Depth,
                        deps(T1),
                        deps(0, T1),
                        {},
                        true),

                    // 34
                    makeTraits(
                        PS::Illum,
                        {},
                        deps(0, T1),
                        {},
                        true),

                    // 35
                    makeTraits(
                        PS::Combiners_Mod_Mod_Mod_Const,
                        deps(T123),
                        deps(0, T123),
                        {},
                        true),

                    // 36
                    makeTraits(
                        PS::Combiners_Mod_Mod_Depth,
                        deps(T12),
                        deps(0, T12),
                        {},
                        true)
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