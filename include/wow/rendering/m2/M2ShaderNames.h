#pragma once

#include <string_view>

#include "wow/rendering/m2/M2VertexShader.h"
#include "wow/rendering/m2/M2PixelShader.h"

namespace wow::rendering::m2
{
    [[nodiscard]]
    constexpr std::string_view vertexShaderName(
        M2VertexShader shader) noexcept
    {
        switch (shader)
        {
        case M2VertexShader::Diffuse_T1:
            return "Diffuse_T1";

        case M2VertexShader::Diffuse_Env:
            return "Diffuse_Env";

        case M2VertexShader::Diffuse_T1_T2:
            return "Diffuse_T1_T2";

        case M2VertexShader::Diffuse_T1_Env:
            return "Diffuse_T1_Env";

        case M2VertexShader::Diffuse_Env_T1:
            return "Diffuse_Env_T1";

        case M2VertexShader::Diffuse_Env_Env:
            return "Diffuse_Env_Env";

        case M2VertexShader::Diffuse_T1_Env_T1:
            return "Diffuse_T1_Env_T1";

        case M2VertexShader::Diffuse_T1_T1:
            return "Diffuse_T1_T1";

        case M2VertexShader::Diffuse_T1_T1_T1:
            return "Diffuse_T1_T1_T1";

        case M2VertexShader::Diffuse_EdgeFade_T1:
            return "Diffuse_EdgeFade_T1";

        case M2VertexShader::Diffuse_T2:
            return "Diffuse_T2";

        case M2VertexShader::Diffuse_T1_Env_T2:
            return "Diffuse_T1_Env_T2";

        case M2VertexShader::Diffuse_EdgeFade_T1_T2:
            return "Diffuse_EdgeFade_T1_T2";

        case M2VertexShader::Diffuse_EdgeFade_Env:
            return "Diffuse_EdgeFade_Env";

        case M2VertexShader::Diffuse_T1_T2_T1:
            return "Diffuse_T1_T2_T1";

        case M2VertexShader::Diffuse_T1_T2_T3:
            return "Diffuse_T1_T2_T3";

        case M2VertexShader::Color_T1_T2_T3:
            return "Color_T1_T2_T3";

        case M2VertexShader::BW_Diffuse_T1:
            return "BW_Diffuse_T1";

        case M2VertexShader::BW_Diffuse_T1_T2:
            return "BW_Diffuse_T1_T2";

        default:
            return "Unknown";
        }
    }

    [[nodiscard]]
    constexpr std::string_view pixelShaderName(
        M2PixelShader shader) noexcept
    {
        switch (shader)
        {
        case M2PixelShader::Combiners_Opaque:
            return "Combiners_Opaque";

        case M2PixelShader::Combiners_Mod:
            return "Combiners_Mod";

        case M2PixelShader::Combiners_Opaque_Mod:
            return "Combiners_Opaque_Mod";

        case M2PixelShader::Combiners_Opaque_Mod2x:
            return "Combiners_Opaque_Mod2x";

        case M2PixelShader::Combiners_Opaque_Mod2xNA:
            return "Combiners_Opaque_Mod2xNA";

        case M2PixelShader::Combiners_Opaque_Opaque:
            return "Combiners_Opaque_Opaque";

        case M2PixelShader::Combiners_Mod_Mod:
            return "Combiners_Mod_Mod";

        case M2PixelShader::Combiners_Mod_Mod2x:
            return "Combiners_Mod_Mod2x";

        case M2PixelShader::Combiners_Mod_Add:
            return "Combiners_Mod_Add";

        case M2PixelShader::Combiners_Mod_Mod2xNA:
            return "Combiners_Mod_Mod2xNA";

        case M2PixelShader::Combiners_Mod_AddNA:
            return "Combiners_Mod_AddNA";

        case M2PixelShader::Combiners_Mod_Opaque:
            return "Combiners_Mod_Opaque";

        case M2PixelShader::Combiners_Opaque_Mod2xNA_Alpha:
            return "Combiners_Opaque_Mod2xNA_Alpha";

        case M2PixelShader::Combiners_Opaque_AddAlpha:
            return "Combiners_Opaque_AddAlpha";

        case M2PixelShader::Combiners_Opaque_AddAlpha_Alpha:
            return "Combiners_Opaque_AddAlpha_Alpha";

        case M2PixelShader::Combiners_Opaque_Mod2xNA_Alpha_Add:
            return "Combiners_Opaque_Mod2xNA_Alpha_Add";

        case M2PixelShader::Combiners_Mod_AddAlpha:
            return "Combiners_Mod_AddAlpha";

        case M2PixelShader::Combiners_Mod_AddAlpha_Alpha:
            return "Combiners_Mod_AddAlpha_Alpha";

        case M2PixelShader::Combiners_Opaque_Alpha_Alpha:
            return "Combiners_Opaque_Alpha_Alpha";

        case M2PixelShader::Combiners_Opaque_Mod2xNA_Alpha_3s:
            return "Combiners_Opaque_Mod2xNA_Alpha_3s";

        case M2PixelShader::Combiners_Opaque_AddAlpha_Wgt:
            return "Combiners_Opaque_AddAlpha_Wgt";

        case M2PixelShader::Combiners_Mod_Add_Alpha:
            return "Combiners_Mod_Add_Alpha";

        case M2PixelShader::Combiners_Opaque_ModNA_Alpha:
            return "Combiners_Opaque_ModNA_Alpha";

        case M2PixelShader::Combiners_Mod_AddAlpha_Wgt:
            return "Combiners_Mod_AddAlpha_Wgt";

        case M2PixelShader::Combiners_Opaque_Mod_Add_Wgt:
            return "Combiners_Opaque_Mod_Add_Wgt";

        case M2PixelShader::Combiners_Opaque_Mod2xNA_Alpha_UnshAlpha:
            return "Combiners_Opaque_Mod2xNA_Alpha_UnshAlpha";

        case M2PixelShader::Combiners_Mod_Dual_Crossfade:
            return "Combiners_Mod_Dual_Crossfade";

        case M2PixelShader::Combiners_Opaque_Mod2xNA_Alpha_Alpha:
            return "Combiners_Opaque_Mod2xNA_Alpha_Alpha";

        case M2PixelShader::Combiners_Mod_Masked_Dual_Crossfade:
            return "Combiners_Mod_Masked_Dual_Crossfade";

        case M2PixelShader::Combiners_Opaque_Alpha:
            return "Combiners_Opaque_Alpha";

        case M2PixelShader::Guild:
            return "Guild";

        case M2PixelShader::Guild_NoBorder:
            return "Guild_NoBorder";

        case M2PixelShader::Guild_Opaque:
            return "Guild_Opaque";

        case M2PixelShader::Combiners_Mod_Depth:
            return "Combiners_Mod_Depth";

        case M2PixelShader::Illum:
            return "Illum";

        case M2PixelShader::Combiners_Mod_Mod_Mod_Const:
            return "Combiners_Mod_Mod_Mod_Const";

        case M2PixelShader::Combiners_Mod_Mod_Depth:
            return "Combiners_Mod_Mod_Depth";

        default:
            return "Unknown";
        }
    }
}