#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>

#include "wow/rendering/m2/M2ShaderNames.h"

namespace wow::rendering::m2
{
    TEST(M2ShaderNamesTests, AllVertexShaderNamesMatch)
    {
        constexpr std::array<std::string_view, 19> expected
        {
            "Diffuse_T1",
            "Diffuse_Env",
            "Diffuse_T1_T2",
            "Diffuse_T1_Env",
            "Diffuse_Env_T1",
            "Diffuse_Env_Env",
            "Diffuse_T1_Env_T1",
            "Diffuse_T1_T1",
            "Diffuse_T1_T1_T1",
            "Diffuse_EdgeFade_T1",
            "Diffuse_T2",
            "Diffuse_T1_Env_T2",
            "Diffuse_EdgeFade_T1_T2",
            "Diffuse_EdgeFade_Env",
            "Diffuse_T1_T2_T1",
            "Diffuse_T1_T2_T3",
            "Color_T1_T2_T3",
            "BW_Diffuse_T1",
            "BW_Diffuse_T1_T2"
        };

        for (std::size_t i = 0; i < expected.size(); ++i)
        {
            SCOPED_TRACE(i);

            EXPECT_EQ(
                vertexShaderName(
                    static_cast<M2VertexShader>(i)),
                expected[i]);
        }
    }

    TEST(M2ShaderNamesTests, AllPixelShaderNamesMatch)
    {
        constexpr std::array<std::string_view, 37> expected
        {
            "Combiners_Opaque",
            "Combiners_Mod",
            "Combiners_Opaque_Mod",
            "Combiners_Opaque_Mod2x",
            "Combiners_Opaque_Mod2xNA",
            "Combiners_Opaque_Opaque",
            "Combiners_Mod_Mod",
            "Combiners_Mod_Mod2x",
            "Combiners_Mod_Add",
            "Combiners_Mod_Mod2xNA",
            "Combiners_Mod_AddNA",
            "Combiners_Mod_Opaque",
            "Combiners_Opaque_Mod2xNA_Alpha",
            "Combiners_Opaque_AddAlpha",
            "Combiners_Opaque_AddAlpha_Alpha",
            "Combiners_Opaque_Mod2xNA_Alpha_Add",
            "Combiners_Mod_AddAlpha",
            "Combiners_Mod_AddAlpha_Alpha",
            "Combiners_Opaque_Alpha_Alpha",
            "Combiners_Opaque_Mod2xNA_Alpha_3s",
            "Combiners_Opaque_AddAlpha_Wgt",
            "Combiners_Mod_Add_Alpha",
            "Combiners_Opaque_ModNA_Alpha",
            "Combiners_Mod_AddAlpha_Wgt",
            "Combiners_Opaque_Mod_Add_Wgt",
            "Combiners_Opaque_Mod2xNA_Alpha_UnshAlpha",
            "Combiners_Mod_Dual_Crossfade",
            "Combiners_Opaque_Mod2xNA_Alpha_Alpha",
            "Combiners_Mod_Masked_Dual_Crossfade",
            "Combiners_Opaque_Alpha",
            "Guild",
            "Guild_NoBorder",
            "Guild_Opaque",
            "Combiners_Mod_Depth",
            "Illum",
            "Combiners_Mod_Mod_Mod_Const",
            "Combiners_Mod_Mod_Depth"
        };

        for (std::size_t i = 0; i < expected.size(); ++i)
        {
            SCOPED_TRACE(i);

            EXPECT_EQ(
                pixelShaderName(
                    static_cast<M2PixelShader>(i)),
                expected[i]);
        }
    }

    TEST(M2ShaderNamesTests, UnknownVertexShaderName)
    {
        EXPECT_EQ(
            vertexShaderName(M2VertexShader::Unknown),
            "Unknown");
    }

    TEST(M2ShaderNamesTests, UnknownPixelShaderName)
    {
        EXPECT_EQ(
            pixelShaderName(M2PixelShader::Unknown),
            "Unknown");
    }

    TEST(M2ShaderNamesTests, InvalidVertexShaderValues)
    {
        for (std::uint16_t i = 19; i <= 255; ++i)
        {
            SCOPED_TRACE(i);

            EXPECT_EQ(
                vertexShaderName(
                    static_cast<M2VertexShader>(i)),
                "Unknown");
        }
    }

    TEST(M2ShaderNamesTests, InvalidPixelShaderValues)
    {
        for (std::uint16_t i = 37; i <= 255; ++i)
        {
            SCOPED_TRACE(i);

            EXPECT_EQ(
                pixelShaderName(
                    static_cast<M2PixelShader>(i)),
                "Unknown");
        }
    }

    TEST(M2ShaderNamesTests, SupportsCompileTimeEvaluation)
    {
        static_assert(
            vertexShaderName(M2VertexShader::Diffuse_T1)
            == "Diffuse_T1");

        static_assert(
            pixelShaderName(M2PixelShader::Combiners_Mod)
            == "Combiners_Mod");

        SUCCEED();
    }
}
namespace wow::rendering::m2
{
    TEST(M2ShaderNamesTests, RecognitionAndNamesAgreeForEveryUnderlyingValue)
    {
        for (unsigned i = 0; i < 256; ++i)
        {
            const auto pixel = static_cast<M2PixelShader>(i);
            const auto vertex = static_cast<M2VertexShader>(i);
            EXPECT_EQ(isKnownPixelShader(pixel), i < 37);
            EXPECT_EQ(isKnownVertexShader(vertex), i < 19);
            EXPECT_EQ(pixelShaderName(pixel) != "Unknown", i < 37);
            EXPECT_EQ(vertexShaderName(vertex) != "Unknown", i < 19);
        }
    }
}
