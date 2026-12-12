#pragma once

#include <cstdint>

namespace wow::rendering::m2
{
    enum class M2VertexShader : std::uint8_t
    {
        Diffuse_T1 = 0,
        Diffuse_Env = 1,
        Diffuse_T1_T2 = 2,
        Diffuse_T1_Env = 3,
        Diffuse_Env_T1 = 4,
        Diffuse_Env_Env = 5,
        Diffuse_T1_Env_T1 = 6,
        Diffuse_T1_T1 = 7,
        Diffuse_T1_T1_T1 = 8,
        Diffuse_EdgeFade_T1 = 9,
        Diffuse_T2 = 10,
        Diffuse_T1_Env_T2 = 11,
        Diffuse_EdgeFade_T1_T2 = 12,
        Diffuse_EdgeFade_Env = 13,
        Diffuse_T1_T2_T1 = 14,
        Diffuse_T1_T2_T3 = 15,
        Color_T1_T2_T3 = 16,
        BW_Diffuse_T1 = 17,
        BW_Diffuse_T1_T2 = 18,

        Unknown = 255
    };
}