#pragma once

#include <cstdint>

namespace wow::rendering::m2
{
    enum class M2PixelShader : std::uint8_t
    {
        Combiners_Opaque = 0,
        Combiners_Mod = 1,
        Combiners_Opaque_Mod = 2,
        Combiners_Opaque_Mod2x = 3,
        Combiners_Opaque_Mod2xNA = 4,
        Combiners_Opaque_Opaque = 5,
        Combiners_Mod_Mod = 6,
        Combiners_Mod_Mod2x = 7,
        Combiners_Mod_Add = 8,
        Combiners_Mod_Mod2xNA = 9,
        Combiners_Mod_AddNA = 10,
        Combiners_Mod_Opaque = 11,
        Combiners_Opaque_Mod2xNA_Alpha = 12,
        Combiners_Opaque_AddAlpha = 13,
        Combiners_Opaque_AddAlpha_Alpha = 14,
        Combiners_Opaque_Mod2xNA_Alpha_Add = 15,
        Combiners_Mod_AddAlpha = 16,
        Combiners_Mod_AddAlpha_Alpha = 17,
        Combiners_Opaque_Alpha_Alpha = 18,
        Combiners_Opaque_Mod2xNA_Alpha_3s = 19,
        Combiners_Opaque_AddAlpha_Wgt = 20,
        Combiners_Mod_Add_Alpha = 21,
        Combiners_Opaque_ModNA_Alpha = 22,
        Combiners_Mod_AddAlpha_Wgt = 23,
        Combiners_Opaque_Mod_Add_Wgt = 24,
        Combiners_Opaque_Mod2xNA_Alpha_UnshAlpha = 25,
        Combiners_Mod_Dual_Crossfade = 26,
        Combiners_Opaque_Mod2xNA_Alpha_Alpha = 27,
        Combiners_Mod_Masked_Dual_Crossfade = 28,
        Combiners_Opaque_Alpha = 29,
        Guild = 30,
        Guild_NoBorder = 31,
        Guild_Opaque = 32,
        Combiners_Mod_Depth = 33,
        Illum = 34,
        Combiners_Mod_Mod_Mod_Const = 35,
        Combiners_Mod_Mod_Depth = 36,

        Unknown = 255
    };
}