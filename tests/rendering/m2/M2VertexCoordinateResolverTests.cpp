#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <cstdint>

#include "wow/rendering/m2/M2VertexCoordinateResolver.h"
#include "wow/rendering/m2/M2ShaderResolver.h"

namespace wow::rendering::m2
{
    namespace
    {
        using VS = M2VertexShader;
        using Source = assets::TextureCoordinateSource;
        using Slot = assets::TextureTransformSlot;

        struct CoordinateTestCase
        {
            VS shader;

            std::array<Source, 3> sources;
            std::array<Slot, 3> transforms;

            bool edgeFade;
        };

        constexpr std::array<CoordinateTestCase, 19>
            CoordinateTestCases
        { {
            {
                VS::Diffuse_T1,
                { Source::UV0, Source::ConstantZero,
                  Source::ConstantZero },
                { Slot::First, Slot::None, Slot::None },
                false
            },
            {
                VS::Diffuse_Env,
                { Source::Environment, Source::ConstantZero,
                  Source::ConstantZero },
                { Slot::None, Slot::None, Slot::None },
                false
            },
            {
                VS::Diffuse_T1_T2,
                { Source::UV0, Source::UV1,
                  Source::ConstantZero },
                { Slot::First, Slot::Second, Slot::None },
                false
            },
            {
                VS::Diffuse_T1_Env,
                { Source::UV0, Source::Environment,
                  Source::ConstantZero },
                { Slot::First, Slot::None, Slot::None },
                false
            },
            {
                VS::Diffuse_Env_T1,
                { Source::Environment, Source::UV0,
                  Source::ConstantZero },
                { Slot::None, Slot::First, Slot::None },
                false
            },
            {
                VS::Diffuse_Env_Env,
                { Source::Environment, Source::Environment,
                  Source::ConstantZero },
                { Slot::None, Slot::None, Slot::None },
                false
            },
            {
                VS::Diffuse_T1_Env_T1,
                { Source::UV0, Source::Environment,
                  Source::UV0 },
                { Slot::First, Slot::None, Slot::First },
                false
            },
            {
                VS::Diffuse_T1_T1,
                { Source::UV0, Source::UV0,
                  Source::ConstantZero },
                { Slot::First, Slot::First, Slot::None },
                false
            },
            {
                VS::Diffuse_T1_T1_T1,
                { Source::UV0, Source::UV0, Source::UV0 },
                { Slot::First, Slot::First, Slot::First },
                false
            },
            {
                VS::Diffuse_EdgeFade_T1,
                { Source::UV0, Source::ConstantZero,
                  Source::ConstantZero },
                { Slot::First, Slot::None, Slot::None },
                true
            },
            {
                VS::Diffuse_T2,
                { Source::UV1, Source::ConstantZero,
                  Source::ConstantZero },
                { Slot::Second, Slot::None, Slot::None },
                false
            },
            {
                VS::Diffuse_T1_Env_T2,
                { Source::UV0, Source::Environment,
                  Source::UV1 },
                { Slot::First, Slot::None, Slot::Second },
                false
            },
            {
                VS::Diffuse_EdgeFade_T1_T2,
                { Source::UV0, Source::UV1,
                  Source::ConstantZero },
                { Slot::First, Slot::Second, Slot::None },
                true
            },
            {
                VS::Diffuse_EdgeFade_Env,
                { Source::Environment, Source::ConstantZero,
                  Source::ConstantZero },
                { Slot::None, Slot::None, Slot::None },
                true
            },
            {
                VS::Diffuse_T1_T2_T1,
                { Source::UV0, Source::UV1, Source::UV0 },
                { Slot::First, Slot::Second, Slot::First },
                false
            },
            {
                VS::Diffuse_T1_T2_T3,
                { Source::UV0, Source::UV1, Source::UV1 },
                { Slot::First, Slot::Second, Slot::None },
                false
            },
            {
                VS::Color_T1_T2_T3,
                { Source::UV1, Source::ConstantZero,
                  Source::UV1 },
                { Slot::Second, Slot::None, Slot::None },
                false
            },
            {
                VS::BW_Diffuse_T1,
                { Source::UV0, Source::ConstantZero,
                  Source::ConstantZero },
                { Slot::First, Slot::None, Slot::None },
                false
            },
            {
                VS::BW_Diffuse_T1_T2,
                { Source::UV0, Source::ConstantZero,
                  Source::ConstantZero },
                { Slot::First, Slot::None, Slot::None },
                false
            }
        } };

        class M2VertexCoordinateMappingTests
            : public testing::TestWithParam<
            CoordinateTestCase>
        {
        };
    }

    TEST_P(
        M2VertexCoordinateMappingTests,
        ResolvesExpectedCoordinateLayout)
    {
        const auto& testCase = GetParam();

        const auto layout =
            M2VertexCoordinateResolver::resolve(
                testCase.shader);

        ASSERT_TRUE(layout.isRecognized());

        EXPECT_EQ(layout.vertexShader, testCase.shader);
        EXPECT_EQ(layout.edgeFade, testCase.edgeFade);

        for (std::size_t i = 0; i < 3; ++i)
        {
            SCOPED_TRACE(i);

            EXPECT_EQ(
                layout.coordinates[i].source,
                testCase.sources[i]);

            EXPECT_EQ(
                layout.coordinates[i].transformSlot,
                testCase.transforms[i]);
        }
    }

    INSTANTIATE_TEST_SUITE_P(
        VertexShaderConfigurations,
        M2VertexCoordinateMappingTests,
        testing::ValuesIn(CoordinateTestCases));

    TEST(M2VertexCoordinateResolverTests, UnknownShaderIsUnrecognized)
    {
        const auto layout =
            M2VertexCoordinateResolver::resolve(VS::Unknown);

        EXPECT_EQ(layout.vertexShader, VS::Unknown);
        EXPECT_FALSE(layout.isRecognized());
        EXPECT_FALSE(layout.edgeFade);
    }

    TEST(M2VertexCoordinateResolverTests, UnknownShaderPreservesUnknownCoordinates)
    {
        const auto layout =
            M2VertexCoordinateResolver::resolve(VS::Unknown);

        for (const auto& coordinate : layout.coordinates)
        {
            EXPECT_EQ(coordinate.source, Source::Unknown);
            EXPECT_EQ(coordinate.transformSlot, Slot::None);
        }
    }

    TEST(M2VertexCoordinateResolverTests, InvalidShaderValueIsPreserved)
    {
        const auto shader = static_cast<VS>(100);

        const auto layout =
            M2VertexCoordinateResolver::resolve(shader);

        EXPECT_EQ(layout.vertexShader, shader);
        EXPECT_FALSE(layout.isRecognized());
    }

    TEST(M2VertexCoordinateResolverTests, FirstInvalidShaderIsUnrecognized)
    {
        const auto layout =
            M2VertexCoordinateResolver::resolve(
                static_cast<VS>(19));

        EXPECT_FALSE(layout.isRecognized());
    }

    TEST(M2VertexCoordinateResolverTests, ExhaustiveShaderRecognition)
    {
        std::size_t recognizedCount = 0;
        std::size_t unknownCount = 0;

        for (std::uint16_t i = 0; i <= 255; ++i)
        {
            SCOPED_TRACE(i);

            const auto shader = static_cast<VS>(i);

            const auto layout =
                M2VertexCoordinateResolver::resolve(shader);

            EXPECT_EQ(layout.vertexShader, shader);

            if (i < 19)
            {
                EXPECT_TRUE(layout.isRecognized());
                ++recognizedCount;
            }
            else
            {
                EXPECT_FALSE(layout.isRecognized());
                EXPECT_FALSE(layout.edgeFade);

                for (const auto& coordinate :
                    layout.coordinates)
                {
                    EXPECT_EQ(
                        coordinate.source,
                        Source::Unknown);

                    EXPECT_EQ(
                        coordinate.transformSlot,
                        Slot::None);
                }

                ++unknownCount;
            }
        }

        EXPECT_EQ(recognizedCount, 19u);
        EXPECT_EQ(unknownCount, 237u);
    }

    TEST(M2VertexCoordinateResolverTests, RepeatedUVsShareTransform)
    {
        const auto layout =
            M2VertexCoordinateResolver::resolve(
                VS::Diffuse_T1_T1_T1);

        EXPECT_EQ(layout.coordinates[0], layout.coordinates[1]);
        EXPECT_EQ(layout.coordinates[1], layout.coordinates[2]);

        EXPECT_EQ(layout.coordinates[0].source, Source::UV0);
        EXPECT_EQ(layout.coordinates[0].transformSlot, Slot::First);
    }

    TEST(M2VertexCoordinateResolverTests, RepeatedEnvironmentCoordinates)
    {
        const auto layout =
            M2VertexCoordinateResolver::resolve(
                VS::Diffuse_Env_Env);

        EXPECT_EQ(layout.coordinates[0], layout.coordinates[1]);

        EXPECT_TRUE(layout.usesEnvironmentMapping());
        EXPECT_FALSE(layout.usesTextureTransforms());
    }

    TEST(M2VertexCoordinateResolverTests, EnvironmentCoordinatesDoNotUseVertexUV)
    {
        const auto layout =
            M2VertexCoordinateResolver::resolve(
                VS::Diffuse_T1_Env_T2);

        const auto& coordinate = layout.coordinates[1];

        EXPECT_TRUE(coordinate.usesGeneratedCoordinates());
        EXPECT_FALSE(coordinate.usesVertexUV());
        EXPECT_FALSE(coordinate.usesTextureTransform());
    }

    TEST(M2VertexCoordinateResolverTests, ThirdOutputCanUseUntransformedUV1)
    {
        const auto layout =
            M2VertexCoordinateResolver::resolve(
                VS::Diffuse_T1_T2_T3);

        const auto& second = layout.coordinates[1];
        const auto& third = layout.coordinates[2];

        EXPECT_EQ(second.source, Source::UV1);
        EXPECT_EQ(third.source, Source::UV1);

        EXPECT_TRUE(second.usesTextureTransform());
        EXPECT_FALSE(third.usesTextureTransform());

        EXPECT_NE(second, third);
    }

    TEST(M2VertexCoordinateResolverTests, ColorShaderUsesActualGLSLMapping)
    {
        const auto layout =
            M2VertexCoordinateResolver::resolve(
                VS::Color_T1_T2_T3);

        EXPECT_EQ(layout.coordinates[0].source, Source::UV1);
        EXPECT_EQ(layout.coordinates[0].transformSlot, Slot::Second);

        EXPECT_EQ(
            layout.coordinates[1].source,
            Source::ConstantZero);

        EXPECT_EQ(layout.coordinates[2].source, Source::UV1);
        EXPECT_EQ(layout.coordinates[2].transformSlot, Slot::None);
    }

    TEST(M2VertexCoordinateResolverTests, BWShaderLeavesSecondOutputZero)
    {
        const auto layout =
            M2VertexCoordinateResolver::resolve(
                VS::BW_Diffuse_T1_T2);

        EXPECT_EQ(layout.coordinates[0].source, Source::UV0);

        EXPECT_EQ(
            layout.coordinates[1].source,
            Source::ConstantZero);

        EXPECT_EQ(
            layout.coordinates[2].source,
            Source::ConstantZero);
    }

    TEST(M2VertexCoordinateResolverTests, ConstantZeroDiffersFromUnknown)
    {
        const auto known =
            M2VertexCoordinateResolver::resolve(
                VS::Diffuse_T1);

        const auto unknown =
            M2VertexCoordinateResolver::resolve(
                VS::Unknown);

        EXPECT_TRUE(known.coordinates[1].hasKnownSource());
        EXPECT_FALSE(unknown.coordinates[1].hasKnownSource());

        EXPECT_NE(
            known.coordinates[1],
            unknown.coordinates[1]);
    }

    TEST(M2VertexCoordinateResolverTests, OnlyThreeShadersEnableEdgeFade)
    {
        std::size_t edgeFadeCount = 0;

        for (std::uint8_t i = 0; i < 19; ++i)
        {
            const auto layout =
                M2VertexCoordinateResolver::resolve(
                    static_cast<VS>(i));

            if (layout.edgeFade)
            {
                ++edgeFadeCount;

                EXPECT_TRUE(
                    i == 9 || i == 12 || i == 13);
            }
        }

        EXPECT_EQ(edgeFadeCount, 3u);
    }

    TEST(M2VertexCoordinateResolverTests, GeneratedAndVertexCoordinatesCanCoexist)
    {
        const auto layout =
            M2VertexCoordinateResolver::resolve(
                VS::Diffuse_T1_Env_T2);

        EXPECT_TRUE(layout.usesEnvironmentMapping());
        EXPECT_TRUE(layout.usesTextureTransforms());

        EXPECT_TRUE(layout.coordinates[0].usesVertexUV());
        EXPECT_TRUE(layout.coordinates[1].usesGeneratedCoordinates());
        EXPECT_TRUE(layout.coordinates[2].usesVertexUV());
    }

    TEST(M2VertexCoordinateResolverTests, ResolutionIsDeterministic)
    {
        const auto first =
            M2VertexCoordinateResolver::resolve(
                VS::Diffuse_T1_Env_T2);

        const auto second =
            M2VertexCoordinateResolver::resolve(
                VS::Diffuse_T1_Env_T2);

        EXPECT_EQ(first, second);
    }

    TEST(M2VertexCoordinateResolverTests, ResolvesDesolaceRock)
    {
        const auto selection =
            M2ShaderResolver::resolve(1, 0x0000);

        ASSERT_TRUE(selection.isRecognized());

        const auto layout =
            M2VertexCoordinateResolver::resolve(
                selection.vertexShader);

        ASSERT_TRUE(layout.isRecognized());

        EXPECT_EQ(layout.vertexShader, VS::Diffuse_T1);

        EXPECT_EQ(layout.coordinates[0].source, Source::UV0);
        EXPECT_EQ(layout.coordinates[0].transformSlot, Slot::First);

        EXPECT_EQ(
            layout.coordinates[1].source,
            Source::ConstantZero);

        EXPECT_EQ(
            layout.coordinates[2].source,
            Source::ConstantZero);

        EXPECT_FALSE(layout.edgeFade);
    }

    TEST(M2VertexCoordinateResolverTests, ResolvesCanopyTreeBatches)
    {
        constexpr std::array<std::uint16_t, 4>
            shaderIds{ 0, 16, 16, 16 };

        const auto expected =
            M2VertexCoordinateResolver::resolve(
                VS::Diffuse_T1);

        for (const auto shaderId : shaderIds)
        {
            const auto selection =
                M2ShaderResolver::resolve(1, shaderId);

            ASSERT_TRUE(selection.isRecognized());

            const auto layout =
                M2VertexCoordinateResolver::resolve(
                    selection.vertexShader);

            EXPECT_EQ(layout, expected);
        }
    }

    TEST(M2VertexCoordinateResolverTests, ResolvesSingleTextureSecondUV)
    {
        const auto selection =
            M2ShaderResolver::resolve(1, 0x4000);

        const auto layout =
            M2VertexCoordinateResolver::resolve(
                selection.vertexShader);

        ASSERT_TRUE(layout.isRecognized());

        EXPECT_EQ(layout.vertexShader, VS::Diffuse_T2);
        EXPECT_EQ(layout.coordinates[0].source, Source::UV1);
        EXPECT_EQ(layout.coordinates[0].transformSlot, Slot::Second);
    }

    TEST(M2VertexCoordinateResolverTests, ResolvesBitEncodedEnvironmentMapping)
    {
        const auto selection =
            M2ShaderResolver::resolve(2, 0x0088);

        const auto layout =
            M2VertexCoordinateResolver::resolve(
                selection.vertexShader);

        ASSERT_TRUE(layout.isRecognized());

        EXPECT_EQ(layout.vertexShader, VS::Diffuse_Env_Env);
        EXPECT_EQ(layout.coordinates[0].source, Source::Environment);
        EXPECT_EQ(layout.coordinates[1].source, Source::Environment);
    }

    TEST(M2VertexCoordinateResolverTests, ResolvesTableEncodedThreeCoordinateShader)
    {
        const auto selection =
            M2ShaderResolver::resolve(3, 0x8014);

        const auto layout =
            M2VertexCoordinateResolver::resolve(
                selection.vertexShader);

        ASSERT_TRUE(layout.isRecognized());

        EXPECT_EQ(layout.vertexShader, VS::Diffuse_T1_Env_T2);

        EXPECT_EQ(layout.coordinates[0].source, Source::UV0);
        EXPECT_EQ(layout.coordinates[1].source, Source::Environment);
        EXPECT_EQ(layout.coordinates[2].source, Source::UV1);
    }

    TEST(M2VertexCoordinateResolverTests, ResolvesTableEncodedColorShader)
    {
        const auto selection =
            M2ShaderResolver::resolve(3, 0x801F);

        const auto layout =
            M2VertexCoordinateResolver::resolve(
                selection.vertexShader);

        ASSERT_TRUE(layout.isRecognized());

        EXPECT_EQ(layout.vertexShader, VS::Color_T1_T2_T3);
        EXPECT_EQ(layout.coordinates[0].source, Source::UV1);

        EXPECT_EQ(
            layout.coordinates[1].source,
            Source::ConstantZero);

        EXPECT_EQ(layout.coordinates[2].source, Source::UV1);
        EXPECT_EQ(layout.coordinates[2].transformSlot, Slot::None);
    }

    TEST(M2VertexCoordinateResolverTests, UnknownNativeShaderPropagates)
    {
        const auto selection =
            M2ShaderResolver::resolve(2, 0x8024);

        ASSERT_FALSE(selection.isRecognized());

        const auto layout =
            M2VertexCoordinateResolver::resolve(
                selection.vertexShader);

        EXPECT_FALSE(layout.isRecognized());
        EXPECT_EQ(layout.vertexShader, VS::Unknown);
    }

    TEST(M2VertexCoordinateResolverTests, AllPredefinedShadersHaveKnownLayouts)
    {
        for (std::uint16_t i = 0; i < 36; ++i)
        {
            SCOPED_TRACE(i);

            const auto selection =
                M2ShaderResolver::resolve(
                    3,
                    static_cast<std::uint16_t>(0x8000u | i));

            ASSERT_TRUE(selection.isRecognized());

            const auto layout =
                M2VertexCoordinateResolver::resolve(
                    selection.vertexShader);

            EXPECT_TRUE(layout.isRecognized());
        }
    }
}