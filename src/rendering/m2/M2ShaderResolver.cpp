#include "wow/rendering/m2/M2ShaderResolver.h"

#include <array>

namespace wow::rendering::m2
{
    namespace
    {
        using VS = M2VertexShader;
        using PS = M2PixelShader;

        struct ShaderPair
        {
            VS vertex;
            PS pixel;
        };

        constexpr std::array<ShaderPair, M2ShaderTableSize>
            ShaderTable
        { {
                // 0
                { VS::Diffuse_T1_Env,
                  PS::Combiners_Opaque_Mod2xNA_Alpha },

                // 1
                { VS::Diffuse_T1_Env,
                PS::Combiners_Opaque_AddAlpha },

                // 2
                { VS::Diffuse_T1_Env,
                PS::Combiners_Opaque_AddAlpha_Alpha },

                // 3
                { VS::Diffuse_T1_Env_T1,
                PS::Combiners_Opaque_Mod2xNA_Alpha_Add },

                // 4
                { VS::Diffuse_T1_Env,
                PS::Combiners_Mod_AddAlpha },

                // 5
                { VS::Diffuse_T1_T1,
                PS::Combiners_Opaque_AddAlpha },

                // 6
                { VS::Diffuse_T1_T1,
                PS::Combiners_Mod_AddAlpha },

                // 7
                { VS::Diffuse_T1_Env,
                PS::Combiners_Mod_AddAlpha_Alpha },

                // 8
                { VS::Diffuse_T1_Env,
                PS::Combiners_Opaque_Alpha_Alpha },

                // 9
                { VS::Diffuse_T1_Env_T1,
                PS::Combiners_Opaque_Mod2xNA_Alpha_3s },

                // 10
                { VS::Diffuse_T1_T1,
                PS::Combiners_Opaque_AddAlpha_Wgt },

                // 11
                { VS::Diffuse_T1_Env,
                PS::Combiners_Mod_Add_Alpha },

                // 12
                { VS::Diffuse_T1_Env,
                PS::Combiners_Opaque_ModNA_Alpha },

                // 13
                { VS::Diffuse_T1_Env,
                PS::Combiners_Mod_AddAlpha_Wgt },

                // 14
                { VS::Diffuse_T1_T1,
                PS::Combiners_Mod_AddAlpha_Wgt },

                // 15
                { VS::Diffuse_T1_T2,
                PS::Combiners_Opaque_AddAlpha_Wgt },

                // 16
                { VS::Diffuse_T1_Env,
                PS::Combiners_Opaque_Mod_Add_Wgt },

                // 17
                { VS::Diffuse_T1_Env_T1,
                PS::Combiners_Opaque_Mod2xNA_Alpha_UnshAlpha },

                // 18
                { VS::Diffuse_T1,
                PS::Combiners_Mod_Dual_Crossfade },

                // 19
                { VS::Diffuse_EdgeFade_T1,
                PS::Combiners_Mod_Depth },

                // 20
                { VS::Diffuse_T1_Env_T2,
                PS::Combiners_Opaque_Mod2xNA_Alpha_Alpha },

                // 21
                { VS::Diffuse_EdgeFade_T1_T2,
                PS::Combiners_Mod_Mod },

                // 22
                { VS::Diffuse_T1_T2,
                PS::Combiners_Mod_Masked_Dual_Crossfade },

                // 23
                { VS::Diffuse_T1_T1,
                PS::Combiners_Opaque_Alpha },

                // 24
                { VS::Diffuse_T1_Env_T2,
                PS::Combiners_Opaque_Mod2xNA_Alpha_UnshAlpha },

                // 25
                { VS::Diffuse_EdgeFade_Env,
                PS::Combiners_Mod_Depth },

                // 26
                { VS::Diffuse_T1_T2_T1,
                PS::Guild },

                // 27
                { VS::Diffuse_T1_T2,
                PS::Guild_NoBorder },

                // 28
                { VS::Diffuse_T1_T2_T1,
                PS::Guild_Opaque },

                // 29
                { VS::Diffuse_T1_T1,
                PS::Illum },

                // 30
                { VS::Diffuse_T1_T2_T3,
                PS::Combiners_Mod_Mod_Mod_Const },

                // 31
                { VS::Color_T1_T2_T3,
                PS::Combiners_Mod_Mod_Mod_Const },

                // 32
                { VS::Diffuse_T1,
                PS::Combiners_Opaque },

                // 33
                { VS::Diffuse_EdgeFade_T1_T2,
                PS::Combiners_Mod_Mod2x },

                // 34
                { VS::Diffuse_EdgeFade_T1,
                PS::Combiners_Mod },

                // 35
                { VS::Diffuse_EdgeFade_T1_T2,
                PS::Combiners_Mod_Mod_Depth }
            } };

        static_assert([] {
            for (const auto& pair : ShaderTable)
                if (!isKnownVertexShader(pair.vertex) || !isKnownPixelShader(pair.pixel)) return false;
            return true;
        }(), "Invalid M2 shader selection table");

        constexpr std::uint16_t FirstEnvironmentMask =
            0x0080;

        constexpr std::uint16_t SecondEnvironmentMask =
            0x0008;

        constexpr std::uint16_t SecondUVMask =
            0x4000;

        constexpr std::uint16_t FirstCombinerMask =
            0x0070;

        constexpr std::uint16_t SecondCombinerMask =
            0x0007;

        constexpr VS resolveBitEncodedVertexShader(
            std::uint16_t textureCount,
            std::uint16_t shaderId) noexcept
        {
            const bool firstEnvironment =
                (shaderId & FirstEnvironmentMask) != 0;

            const bool secondEnvironment =
                (shaderId & SecondEnvironmentMask) != 0;

            const bool secondUV =
                (shaderId & SecondUVMask) != 0;

            if (textureCount == 1)
            {
                if (firstEnvironment)
                {
                    return VS::Diffuse_Env;
                }

                return secondUV
                    ? VS::Diffuse_T2
                    : VS::Diffuse_T1;
            }

            if (firstEnvironment)
            {
                return secondEnvironment
                    ? VS::Diffuse_Env_Env
                    : VS::Diffuse_Env_T1;
            }

            if (secondEnvironment)
            {
                return VS::Diffuse_T1_Env;
            }

            return secondUV
                ? VS::Diffuse_T1_T2
                : VS::Diffuse_T1_T1;
        }

        constexpr PS resolveBitEncodedPixelShader(
            std::uint16_t textureCount,
            std::uint16_t shaderId) noexcept
        {
            const bool firstModulated =
                (shaderId & FirstCombinerMask) != 0;

            if (textureCount == 1)
            {
                return firstModulated
                    ? PS::Combiners_Mod
                    : PS::Combiners_Opaque;
            }

            const auto secondCombiner =
                shaderId & SecondCombinerMask;

            if (firstModulated)
            {
                switch (secondCombiner)
                {
                case 3:
                    return PS::Combiners_Mod_Add;

                case 4:
                    return PS::Combiners_Mod_Mod2x;

                case 6:
                    return PS::Combiners_Mod_Mod2xNA;

                case 7:
                    return PS::Combiners_Mod_AddNA;

                default:
                    return PS::Combiners_Mod_Mod;
                }
            }

            switch (secondCombiner)
            {
            case 0:
                return PS::Combiners_Opaque_Opaque;

            case 3:
            case 7:
                return PS::Combiners_Opaque_AddAlpha;

            case 4:
                return PS::Combiners_Opaque_Mod2x;

            case 6:
                return PS::Combiners_Opaque_Mod2xNA;

            default:
                return PS::Combiners_Opaque_Mod;
            }
        }
    }

    M2ShaderSelection M2ShaderResolver::resolve(
        std::uint16_t textureCount,
        std::uint16_t shaderId) noexcept
    {
        M2ShaderSelection selection;

        selection.nativeShaderId = shaderId;
        selection.textureCount = textureCount;

        if (selection.isTableEncoded())
        {
            const auto tableIndex =
                static_cast<std::size_t>(
                    shaderId & M2ShaderTableIndexMask);

            if (tableIndex >= ShaderTable.size())
            {
                return selection;
            }

            const auto& pair = ShaderTable[tableIndex];

            selection.vertexShader = pair.vertex;
            selection.pixelShader = pair.pixel;

            return selection;
        }

        selection.vertexShader =
            resolveBitEncodedVertexShader(
                textureCount, shaderId);

        selection.pixelShader =
            resolveBitEncodedPixelShader(
                textureCount, shaderId);

        return selection;
    }
}