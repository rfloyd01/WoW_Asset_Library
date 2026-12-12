#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <cstdint>

#include "wow/rendering/m2/M2ShaderResolver.h"

namespace wow::rendering::m2
{
    namespace
    {
        using VS = M2VertexShader;
        using PS = M2PixelShader;

        struct TableTestCase
        {
            std::uint16_t tableIndex;
            std::uint8_t expectedVertex;
            std::uint8_t expectedPixel;
        };

        constexpr std::array<TableTestCase, 36>
            TableTestCases
        { {
            {  0,  3, 12 },
            {  1,  3, 13 },
            {  2,  3, 14 },
            {  3,  6, 15 },
            {  4,  3, 16 },
            {  5,  7, 13 },
            {  6,  7, 16 },
            {  7,  3, 17 },
            {  8,  3, 18 },
            {  9,  6, 19 },
            { 10,  7, 20 },
            { 11,  3, 21 },
            { 12,  3, 22 },
            { 13,  3, 23 },
            { 14,  7, 23 },
            { 15,  2, 20 },
            { 16,  3, 24 },
            { 17,  6, 25 },
            { 18,  0, 26 },
            { 19,  9, 33 },
            { 20, 11, 27 },
            { 21, 12,  6 },
            { 22,  2, 28 },
            { 23,  7, 29 },
            { 24, 11, 25 },
            { 25, 13, 33 },
            { 26, 14, 30 },
            { 27,  2, 31 },
            { 28, 14, 32 },
            { 29,  7, 34 },
            { 30, 15, 35 },
            { 31, 16, 35 },
            { 32,  0,  0 },
            { 33, 12,  7 },
            { 34,  9,  1 },
            { 35, 12, 36 }
        } };

        class M2ShaderTableTests
            : public testing::TestWithParam<TableTestCase>
        {
        };
    }

    TEST_P(M2ShaderTableTests, ResolvesPredefinedShaderPair)
    {
        const auto& testCase = GetParam();

        const auto shaderId =
            static_cast<std::uint16_t>(
                0x8000u | testCase.tableIndex);

        const auto selection =
            M2ShaderResolver::resolve(2, shaderId);

        EXPECT_TRUE(selection.isTableEncoded());
        EXPECT_TRUE(selection.isRecognized());

        EXPECT_EQ(selection.nativeShaderId, shaderId);
        EXPECT_EQ(selection.textureCount, 2u);

        EXPECT_EQ(
            static_cast<std::uint8_t>(
                selection.vertexShader),
            testCase.expectedVertex);

        EXPECT_EQ(
            static_cast<std::uint8_t>(
                selection.pixelShader),
            testCase.expectedPixel);
    }

    INSTANTIATE_TEST_SUITE_P(
        PredefinedShaders,
        M2ShaderTableTests,
        testing::ValuesIn(TableTestCases));

    namespace
    {
        struct VertexShaderTestCase
        {
            std::uint16_t textureCount;
            std::uint16_t shaderId;
            VS expected;
        };

        class M2BitEncodedVertexShaderTests
            : public testing::TestWithParam<
            VertexShaderTestCase>
        {
        };
    }

    TEST_P(
        M2BitEncodedVertexShaderTests,
        ResolvesVertexShader)
    {
        const auto& testCase = GetParam();

        const auto selection =
            M2ShaderResolver::resolve(
                testCase.textureCount,
                testCase.shaderId);

        EXPECT_TRUE(selection.isBitEncoded());
        EXPECT_TRUE(selection.isRecognized());

        EXPECT_EQ(
            selection.vertexShader,
            testCase.expected);
    }

    INSTANTIATE_TEST_SUITE_P(
        VertexConfigurations,
        M2BitEncodedVertexShaderTests,
        testing::Values(
            // Single texture: all combinations of
            // bits 0x80, 0x08 and 0x4000.

            VertexShaderTestCase
            { 1, 0x0000, VS::Diffuse_T1 },

            VertexShaderTestCase
            { 1, 0x0008, VS::Diffuse_T1 },

            VertexShaderTestCase
            { 1, 0x4000, VS::Diffuse_T2 },

            VertexShaderTestCase
            { 1, 0x4008, VS::Diffuse_T2 },

            VertexShaderTestCase
            { 1, 0x0080, VS::Diffuse_Env },

            VertexShaderTestCase
            { 1, 0x0088, VS::Diffuse_Env },

            VertexShaderTestCase
            { 1, 0x4080, VS::Diffuse_Env },

            VertexShaderTestCase
            { 1, 0x4088, VS::Diffuse_Env },

            // Multiple textures: all combinations.

            VertexShaderTestCase
            { 2, 0x0000, VS::Diffuse_T1_T1 },

            VertexShaderTestCase
            { 2, 0x0008, VS::Diffuse_T1_Env },

            VertexShaderTestCase
            { 2, 0x4000, VS::Diffuse_T1_T2 },

            VertexShaderTestCase
            { 2, 0x4008, VS::Diffuse_T1_Env },

            VertexShaderTestCase
            { 2, 0x0080, VS::Diffuse_Env_T1 },

            VertexShaderTestCase
            { 2, 0x0088, VS::Diffuse_Env_Env },

            VertexShaderTestCase
            { 2, 0x4080, VS::Diffuse_Env_T1 },

            VertexShaderTestCase
            { 2, 0x4088, VS::Diffuse_Env_Env }
        ));

    namespace
    {
        struct PixelShaderTestCase
        {
            std::uint16_t textureCount;
            std::uint16_t shaderId;
            PS expected;
        };

        class M2BitEncodedPixelShaderTests
            : public testing::TestWithParam<
            PixelShaderTestCase>
        {
        };
    }

    TEST_P(
        M2BitEncodedPixelShaderTests,
        ResolvesPixelShader)
    {
        const auto& testCase = GetParam();

        const auto selection =
            M2ShaderResolver::resolve(
                testCase.textureCount,
                testCase.shaderId);

        EXPECT_TRUE(selection.isBitEncoded());
        EXPECT_TRUE(selection.isRecognized());

        EXPECT_EQ(
            selection.pixelShader,
            testCase.expected);
    }

    INSTANTIATE_TEST_SUITE_P(
        PixelConfigurations,
        M2BitEncodedPixelShaderTests,
        testing::Values(
            // Single-texture configurations.

            PixelShaderTestCase
            { 1, 0x00, PS::Combiners_Opaque },

            PixelShaderTestCase
            { 1, 0x10, PS::Combiners_Mod },

            PixelShaderTestCase
            { 1, 0x20, PS::Combiners_Mod },

            PixelShaderTestCase
            { 1, 0x30, PS::Combiners_Mod },

            PixelShaderTestCase
            { 1, 0x40, PS::Combiners_Mod },

            PixelShaderTestCase
            { 1, 0x50, PS::Combiners_Mod },

            PixelShaderTestCase
            { 1, 0x60, PS::Combiners_Mod },

            PixelShaderTestCase
            { 1, 0x70, PS::Combiners_Mod },

            // Multi-texture, first combiner opaque.

            PixelShaderTestCase
            { 2, 0x00, PS::Combiners_Opaque_Opaque },

            PixelShaderTestCase
            { 2, 0x01, PS::Combiners_Opaque_Mod },

            PixelShaderTestCase
            { 2, 0x02, PS::Combiners_Opaque_Mod },

            PixelShaderTestCase
            { 2, 0x03, PS::Combiners_Opaque_AddAlpha },

            PixelShaderTestCase
            { 2, 0x04, PS::Combiners_Opaque_Mod2x },

            PixelShaderTestCase
            { 2, 0x05, PS::Combiners_Opaque_Mod },

            PixelShaderTestCase
            { 2, 0x06, PS::Combiners_Opaque_Mod2xNA },

            PixelShaderTestCase
            { 2, 0x07, PS::Combiners_Opaque_AddAlpha },

            // Multi-texture, first combiner modulated.

            PixelShaderTestCase
            { 2, 0x10, PS::Combiners_Mod_Mod },

            PixelShaderTestCase
            { 2, 0x11, PS::Combiners_Mod_Mod },

            PixelShaderTestCase
            { 2, 0x12, PS::Combiners_Mod_Mod },

            PixelShaderTestCase
            { 2, 0x13, PS::Combiners_Mod_Add },

            PixelShaderTestCase
            { 2, 0x14, PS::Combiners_Mod_Mod2x },

            PixelShaderTestCase
            { 2, 0x15, PS::Combiners_Mod_Mod },

            PixelShaderTestCase
            { 2, 0x16, PS::Combiners_Mod_Mod2xNA },

            PixelShaderTestCase
            { 2, 0x17, PS::Combiners_Mod_AddNA }
        ));

    TEST(M2ShaderResolverTests, DefaultSelectionIsUnknown)
    {
        const M2ShaderSelection selection;

        EXPECT_FALSE(selection.hasKnownVertexShader());
        EXPECT_FALSE(selection.hasKnownPixelShader());
        EXPECT_FALSE(selection.isRecognized());
    }

    TEST(M2ShaderResolverTests, RejectsInvalidVertexEnum)
    {
        M2ShaderSelection selection;

        selection.vertexShader = static_cast<VS>(100);
        selection.pixelShader = PS::Combiners_Opaque;

        EXPECT_FALSE(selection.hasKnownVertexShader());
        EXPECT_TRUE(selection.hasKnownPixelShader());
        EXPECT_FALSE(selection.isRecognized());
    }

    TEST(M2ShaderResolverTests, RejectsInvalidPixelEnum)
    {
        M2ShaderSelection selection;

        selection.vertexShader = VS::Diffuse_T1;
        selection.pixelShader = static_cast<PS>(100);

        EXPECT_TRUE(selection.hasKnownVertexShader());
        EXPECT_FALSE(selection.hasKnownPixelShader());
        EXPECT_FALSE(selection.isRecognized());
    }

    TEST(M2ShaderResolverTests, PreservesNativeInputs)
    {
        const auto selection =
            M2ShaderResolver::resolve(4, 0x8016);

        EXPECT_EQ(selection.textureCount, 4u);
        EXPECT_EQ(selection.nativeShaderId, 0x8016u);
    }

    TEST(M2ShaderResolverTests, FirstTableIndexIsValid)
    {
        const auto selection =
            M2ShaderResolver::resolve(2, 0x8000);

        EXPECT_TRUE(selection.isRecognized());
        EXPECT_TRUE(selection.isTableEncoded());
        EXPECT_FALSE(selection.isBitEncoded());
    }

    TEST(M2ShaderResolverTests, LastTableIndexIsValid)
    {
        const auto selection =
            M2ShaderResolver::resolve(2, 0x8023);

        EXPECT_TRUE(selection.isRecognized());

        EXPECT_EQ(
            selection.vertexShader,
            VS::Diffuse_EdgeFade_T1_T2);

        EXPECT_EQ(
            selection.pixelShader,
            PS::Combiners_Mod_Mod_Depth);
    }

    TEST(M2ShaderResolverTests, FirstInvalidTableIndexIsUnknown)
    {
        const auto selection =
            M2ShaderResolver::resolve(2, 0x8024);

        EXPECT_FALSE(selection.isRecognized());

        EXPECT_EQ(selection.vertexShader, VS::Unknown);
        EXPECT_EQ(selection.pixelShader, PS::Unknown);
    }

    TEST(M2ShaderResolverTests, MaximumShaderIdIsUnknown)
    {
        const auto selection =
            M2ShaderResolver::resolve(4, 0xFFFF);

        EXPECT_TRUE(selection.isTableEncoded());
        EXPECT_FALSE(selection.isRecognized());

        EXPECT_EQ(selection.nativeShaderId, 0xFFFFu);
        EXPECT_EQ(selection.textureCount, 4u);
    }

    TEST(M2ShaderResolverTests, MaximumBitEncodedIdIsRecognized)
    {
        const auto selection =
            M2ShaderResolver::resolve(2, 0x7FFF);

        EXPECT_TRUE(selection.isBitEncoded());
        EXPECT_TRUE(selection.isRecognized());

        EXPECT_EQ(
            selection.vertexShader,
            VS::Diffuse_Env_Env);

        EXPECT_EQ(
            selection.pixelShader,
            PS::Combiners_Mod_AddNA);
    }

    TEST(M2ShaderResolverTests, TableEncodingIgnoresTextureCount)
    {
        const auto expected =
            M2ShaderResolver::resolve(2, 0x8016);

        for (std::uint16_t count = 0; count <= 8; ++count)
        {
            const auto selection =
                M2ShaderResolver::resolve(count, 0x8016);

            EXPECT_EQ(
                selection.vertexShader,
                expected.vertexShader);

            EXPECT_EQ(
                selection.pixelShader,
                expected.pixelShader);

            EXPECT_EQ(selection.textureCount, count);
        }
    }

    TEST(M2ShaderResolverTests, ZeroTexturesUsesNonSingleBranch)
    {
        const auto selection =
            M2ShaderResolver::resolve(0, 0);

        EXPECT_TRUE(selection.isRecognized());

        EXPECT_EQ(
            selection.vertexShader,
            VS::Diffuse_T1_T1);

        EXPECT_EQ(
            selection.pixelShader,
            PS::Combiners_Opaque_Opaque);
    }

    TEST(M2ShaderResolverTests, ThreeTexturesUsesNonSingleBranch)
    {
        const auto selection =
            M2ShaderResolver::resolve(3, 0x0014);

        EXPECT_EQ(
            selection.vertexShader,
            VS::Diffuse_T1_T1);

        EXPECT_EQ(
            selection.pixelShader,
            PS::Combiners_Mod_Mod2x);
    }

    TEST(M2ShaderResolverTests, MaximumTextureCountIsPreserved)
    {
        const auto selection =
            M2ShaderResolver::resolve(65535, 0);

        EXPECT_EQ(selection.textureCount, 65535u);
        EXPECT_TRUE(selection.isRecognized());

        EXPECT_EQ(
            selection.vertexShader,
            VS::Diffuse_T1_T1);
    }

    TEST(M2ShaderResolverTests, SingleTextureIgnoresSecondCombiner)
    {
        for (std::uint16_t bits = 0; bits < 8; ++bits)
        {
            const auto opaque =
                M2ShaderResolver::resolve(1, bits);

            const auto modulated =
                M2ShaderResolver::resolve(
                    1,
                    static_cast<std::uint16_t>(0x10 | bits));

            EXPECT_EQ(
                opaque.pixelShader,
                PS::Combiners_Opaque);

            EXPECT_EQ(
                modulated.pixelShader,
                PS::Combiners_Mod);
        }
    }

    TEST(M2ShaderResolverTests, VertexBitsDoNotChangePixelShader)
    {
        const auto first =
            M2ShaderResolver::resolve(2, 0x0014);

        const auto second =
            M2ShaderResolver::resolve(2, 0x409C);

        EXPECT_EQ(first.pixelShader, second.pixelShader);
        EXPECT_NE(first.vertexShader, second.vertexShader);
    }

    TEST(M2ShaderResolverTests, PixelBitsDoNotChangeVertexShader)
    {
        const auto first =
            M2ShaderResolver::resolve(2, 0x4000);

        const auto second =
            M2ShaderResolver::resolve(2, 0x4077);

        EXPECT_EQ(first.vertexShader, second.vertexShader);
        EXPECT_NE(first.pixelShader, second.pixelShader);
    }

    TEST(M2ShaderResolverTests, UnusedBitsDoNotChangeSelection)
    {
        const auto first =
            M2ShaderResolver::resolve(2, 0x0014);

        const auto second =
            M2ShaderResolver::resolve(2, 0x3F14);

        EXPECT_EQ(first.vertexShader, second.vertexShader);
        EXPECT_EQ(first.pixelShader, second.pixelShader);

        EXPECT_NE(
            first.nativeShaderId,
            second.nativeShaderId);
    }

    TEST(M2ShaderResolverTests, IdenticalInputsCompareEqual)
    {
        const auto first =
            M2ShaderResolver::resolve(3, 0x8012);

        const auto second =
            M2ShaderResolver::resolve(3, 0x8012);

        EXPECT_EQ(first, second);
    }

    TEST(M2ShaderResolverTests, EqualityIncludesNativeInputs)
    {
        const auto first =
            M2ShaderResolver::resolve(1, 0x0000);

        const auto second =
            M2ShaderResolver::resolve(1, 0x0001);

        EXPECT_EQ(first.vertexShader, second.vertexShader);
        EXPECT_EQ(first.pixelShader, second.pixelShader);

        EXPECT_NE(first, second);
    }

    TEST(M2ShaderResolverTests, RecognitionSupportsConstexpr)
    {
        constexpr M2ShaderSelection selection
        {
            .nativeShaderId = 0x8000,
            .textureCount = 2,
            .vertexShader = VS::Diffuse_T1_Env,
            .pixelShader = PS::Combiners_Opaque_Mod2xNA_Alpha
        };

        static_assert(selection.isTableEncoded());
        static_assert(selection.hasKnownVertexShader());
        static_assert(selection.hasKnownPixelShader());
        static_assert(selection.isRecognized());

        SUCCEED();
    }

    TEST(M2ShaderResolverTests, ResolvesDesolaceRock)
    {
        const auto selection =
            M2ShaderResolver::resolve(1, 0);

        EXPECT_TRUE(selection.isRecognized());

        EXPECT_EQ(
            selection.vertexShader,
            VS::Diffuse_T1);

        EXPECT_EQ(
            selection.pixelShader,
            PS::Combiners_Opaque);
    }

    TEST(M2ShaderResolverTests, ResolvesCanopyTreeBatches)
    {
        constexpr std::array<std::uint16_t, 4>
            shaderIds{ 0, 16, 16, 16 };

        constexpr std::array<PS, 4>
            expectedPixelShaders
        {
            PS::Combiners_Opaque,
            PS::Combiners_Mod,
            PS::Combiners_Mod,
            PS::Combiners_Mod
        };

        for (std::size_t i = 0; i < shaderIds.size(); ++i)
        {
            SCOPED_TRACE(i);

            const auto selection =
                M2ShaderResolver::resolve(1, shaderIds[i]);

            EXPECT_TRUE(selection.isRecognized());

            EXPECT_EQ(
                selection.vertexShader,
                VS::Diffuse_T1);

            EXPECT_EQ(
                selection.pixelShader,
                expectedPixelShaders[i]);
        }
    }

    TEST(M2ShaderResolverTests, ExhaustiveBitEncodedVertexMapping)
    {
        constexpr std::array<std::uint8_t, 8>
            singleTextureExpected
        {
            0, 10, 0, 10, 1, 1, 1, 1
        };

        constexpr std::array<std::uint8_t, 8>
            multiTextureExpected
        {
            7, 2, 3, 3, 4, 4, 5, 5
        };

        for (std::uint32_t id = 0; id < 0x8000; ++id)
        {
            const auto shaderId =
                static_cast<std::uint16_t>(id);

            const std::size_t index =
                ((id & 0x0080) ? 4u : 0u) |
                ((id & 0x0008) ? 2u : 0u) |
                ((id & 0x4000) ? 1u : 0u);

            const auto single =
                M2ShaderResolver::resolve(1, shaderId);

            const auto multi =
                M2ShaderResolver::resolve(2, shaderId);

            ASSERT_EQ(
                static_cast<std::uint8_t>(
                    single.vertexShader),
                singleTextureExpected[index])
                << "Shader ID: " << id;

            ASSERT_EQ(
                static_cast<std::uint8_t>(
                    multi.vertexShader),
                multiTextureExpected[index])
                << "Shader ID: " << id;
        }
    }

    TEST(M2ShaderResolverTests, ExhaustiveBitEncodedPixelMapping)
    {
        constexpr std::array<std::uint8_t, 8>
            opaqueExpected
        {
            5, 2, 2, 13, 3, 2, 4, 13
        };

        constexpr std::array<std::uint8_t, 8>
            modulatedExpected
        {
            6, 6, 6, 8, 7, 6, 9, 10
        };

        for (std::uint32_t id = 0; id < 0x8000; ++id)
        {
            const auto shaderId =
                static_cast<std::uint16_t>(id);

            const bool modulated =
                (id & 0x70) != 0;

            const std::size_t index = id & 7u;

            const auto single =
                M2ShaderResolver::resolve(1, shaderId);

            const auto multi =
                M2ShaderResolver::resolve(2, shaderId);

            const auto expectedSingle =
                modulated ? 1u : 0u;

            const auto expectedMulti =
                modulated
                ? modulatedExpected[index]
                : opaqueExpected[index];

            ASSERT_EQ(
                static_cast<std::uint8_t>(
                    single.pixelShader),
                expectedSingle)
                << "Shader ID: " << id;

            ASSERT_EQ(
                static_cast<std::uint8_t>(
                    multi.pixelShader),
                expectedMulti)
                << "Shader ID: " << id;
        }
    }

    TEST(M2ShaderResolverTests, ExhaustiveTableEncodedMapping)
    {
        std::size_t recognizedCount = 0;
        std::size_t unknownCount = 0;

        for (std::uint32_t index = 0;
            index < 0x8000;
            ++index)
        {
            const auto shaderId =
                static_cast<std::uint16_t>(
                    0x8000u | index);

            const auto selection =
                M2ShaderResolver::resolve(2, shaderId);

            ASSERT_TRUE(selection.isTableEncoded());

            ASSERT_EQ(
                selection.nativeShaderId,
                shaderId);

            if (index < TableTestCases.size())
            {
                const auto& expected =
                    TableTestCases[index];

                ASSERT_TRUE(selection.isRecognized());

                ASSERT_EQ(
                    static_cast<std::uint8_t>(
                        selection.vertexShader),
                    expected.expectedVertex);

                ASSERT_EQ(
                    static_cast<std::uint8_t>(
                        selection.pixelShader),
                    expected.expectedPixel);

                ++recognizedCount;
            }
            else
            {
                ASSERT_FALSE(selection.isRecognized());

                ASSERT_EQ(
                    selection.vertexShader,
                    VS::Unknown);

                ASSERT_EQ(
                    selection.pixelShader,
                    PS::Unknown);

                ++unknownCount;
            }
        }

        EXPECT_EQ(recognizedCount, 36u);
        EXPECT_EQ(unknownCount, 32732u);
    }
}