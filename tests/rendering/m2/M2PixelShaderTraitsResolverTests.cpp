#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <cstdint>

#include "wow/rendering/m2/M2PixelShaderTraitsResolver.h"
#include "wow/rendering/m2/M2ShaderResolver.h"
#include "wow/rendering/m2/M2VertexCoordinateResolver.h"

namespace wow::rendering::m2
{
    namespace
    {
        using PS = M2PixelShader;
        using Blend = assets::BlendMode;
        using Dependencies = M2ShaderDependencies;

        struct TraitsTestCase
        {
            std::uint8_t shaderId;

            Dependencies diffuse;
            Dependencies discardAlpha;
            Dependencies specular;

            bool canDiscard;
        };

        // Dependency fields: RGB mask, alpha mask, weight mask.
        constexpr std::array<TraitsTestCase, 37> TestCases
        { {
            {  0, {1,0,0}, {0,0,0},  {0,0,0}, false },
            {  1, {1,0,0}, {0,1,0},  {0,0,0}, true  },
            {  2, {3,0,0}, {0,2,0},  {0,0,0}, true  },
            {  3, {3,0,0}, {0,2,0},  {0,0,0}, true  },
            {  4, {3,0,0}, {0,0,0},  {0,0,0}, false },
            {  5, {3,0,0}, {0,0,0},  {0,0,0}, false },
            {  6, {3,0,0}, {0,3,0},  {0,0,0}, true  },
            {  7, {3,0,0}, {0,3,0},  {0,0,0}, true  },
            {  8, {1,0,0}, {0,3,0},  {2,0,0}, true  },
            {  9, {3,0,0}, {0,1,0},  {0,0,0}, true  },
            { 10, {1,0,0}, {0,1,0},  {2,0,0}, true  },
            { 11, {3,0,0}, {0,1,0},  {0,0,0}, true  },
            { 12, {3,1,0}, {0,0,0},  {0,0,0}, false },
            { 13, {1,0,0}, {0,0,0},  {2,2,0}, false },
            { 14, {1,0,0}, {0,0,0},  {2,3,0}, false },
            { 15, {3,1,0}, {0,0,0},  {4,4,4}, false },
            { 16, {1,0,0}, {0,1,0},  {2,2,0}, true  },
            { 17, {1,0,0}, {2,3,0},  {2,3,0}, true  },
            { 18, {3,3,0}, {0,0,0},  {0,0,0}, false },
            { 19, {7,4,0}, {0,0,0},  {0,0,0}, false },
            { 20, {1,0,0}, {0,0,0},  {2,2,2}, false },
            { 21, {1,0,0}, {0,3,0},  {2,1,0}, true  },
            { 22, {3,1,0}, {0,0,0},  {0,0,0}, false },
            { 23, {1,0,0}, {0,1,0},  {2,2,2}, true  },
            { 24, {3,2,0}, {0,0,0},  {1,1,1}, false },
            { 25, {3,5,4}, {0,0,0},  {4,4,4}, false },
            { 26, {7,0,6}, {0,7,6},  {0,0,0}, true  },
            { 27, {7,5,0}, {0,0,0},  {0,0,0}, false },
            { 28, {7,0,6}, {0,15,6}, {0,0,0}, true  },
            { 29, {3,2,0}, {0,0,0},  {0,0,0}, false },
            { 30, {7,6,0}, {0,1,0},  {0,0,0}, true  },
            { 31, {3,2,0}, {0,1,0},  {0,0,0}, true  },
            { 32, {7,6,0}, {0,0,0},  {0,0,0}, false },
            { 33, {1,0,0}, {0,1,0},  {0,0,0}, true  },
            { 34, {0,0,0}, {0,1,0},  {0,0,0}, true  },
            { 35, {7,0,0}, {0,7,0},  {0,0,0}, true  },
            { 36, {3,0,0}, {0,3,0},  {0,0,0}, true  }
        } };

        class M2PixelShaderMappingTests
            : public testing::TestWithParam<TraitsTestCase>
        {
        };
    }

    TEST_P(M2PixelShaderMappingTests, ResolvesExpectedTraits)
    {
        const auto& expected = GetParam();

        const auto shader =
            static_cast<PS>(expected.shaderId);

        const auto traits =
            M2PixelShaderTraitsResolver::resolve(shader);

        ASSERT_TRUE(traits.isRecognized());

        EXPECT_EQ(traits.pixelShader, shader);
        EXPECT_EQ(traits.diffuse, expected.diffuse);
        EXPECT_EQ(traits.discardAlpha, expected.discardAlpha);
        EXPECT_EQ(traits.specular, expected.specular);
        EXPECT_EQ(traits.canDiscard, expected.canDiscard);

        const bool overrideCoordinates =
            expected.shaderId >= 26 &&
            expected.shaderId <= 28;

        const std::array<std::uint8_t, 4> expectedCoordinates =
            overrideCoordinates
            ? std::array<std::uint8_t, 4>{ 0, 0, 0, 1 }
        : std::array<std::uint8_t, 4>{ 0, 1, 2, 1 };

        EXPECT_EQ(
            traits.coordinateOutputs,
            expectedCoordinates);
    }

    INSTANTIATE_TEST_SUITE_P(
        PixelShaderConfigurations,
        M2PixelShaderMappingTests,
        testing::ValuesIn(TestCases));

    TEST(M2PixelShaderTraitsResolverTests, UnknownShaderIsUnrecognized)
    {
        const auto traits =
            M2PixelShaderTraitsResolver::resolve(PS::Unknown);

        EXPECT_EQ(traits.pixelShader, PS::Unknown);
        EXPECT_FALSE(traits.isRecognized());
        EXPECT_TRUE(traits.allCalculationDependencies().empty());
    }

    TEST(M2PixelShaderTraitsResolverTests, ExhaustiveShaderRecognition)
    {
        std::size_t recognizedCount = 0;

        for (std::uint16_t i = 0; i <= 255; ++i)
        {
            SCOPED_TRACE(i);

            const auto shader = static_cast<PS>(i);

            const auto traits =
                M2PixelShaderTraitsResolver::resolve(shader);

            EXPECT_EQ(traits.pixelShader, shader);

            if (i < 37)
            {
                EXPECT_TRUE(traits.isRecognized());
                ++recognizedCount;
            }
            else
            {
                EXPECT_FALSE(traits.isRecognized());
                EXPECT_FALSE(traits.canDiscard);
                EXPECT_TRUE(
                    traits.allCalculationDependencies().empty());

                for (const auto output :
                    traits.coordinateOutputs)
                {
                    EXPECT_EQ(
                        output,
                        M2UnknownCoordinateOutput);
                }
            }
        }

        EXPECT_EQ(recognizedCount, 37u);
    }

    TEST(M2PixelShaderTraitsResolverTests, OnlyThreeShadersOverrideCoordinates)
    {
        std::size_t overrideCount = 0;

        for (std::uint8_t i = 0; i < 37; ++i)
        {
            const auto traits =
                M2PixelShaderTraitsResolver::resolve(
                    static_cast<PS>(i));

            if (traits.coordinateOutputs[1] == 0)
            {
                ++overrideCount;

                EXPECT_TRUE(i >= 26 && i <= 28);
                EXPECT_EQ(traits.coordinateOutputs[2], 0u);
            }

            EXPECT_EQ(traits.coordinateOutputs[0], 0u);
            EXPECT_EQ(traits.coordinateOutputs[3], 1u);
        }

        EXPECT_EQ(overrideCount, 3u);
    }

    TEST(M2PixelShaderTraitsResolverTests, OnlyShader28UsesFourthTexture)
    {
        for (std::uint8_t i = 0; i < 37; ++i)
        {
            SCOPED_TRACE(i);

            const auto traits =
                M2PixelShaderTraitsResolver::resolve(
                    static_cast<PS>(i));

            const auto deps =
                traits.allCalculationDependencies();

            EXPECT_EQ(deps.usesTexture(3), i == 28);
            EXPECT_FALSE(deps.usesTextureRgb(3));
        }
    }

    TEST(M2PixelShaderTraitsResolverTests, OpaqueShaderDoesNotRequireTextureAlpha)
    {
        const auto traits =
            M2PixelShaderTraitsResolver::resolve(
                PS::Combiners_Opaque);

        EXPECT_TRUE(traits.diffuse.usesTextureRgb(0));
        EXPECT_FALSE(traits.diffuse.usesTextureAlpha(0));
        EXPECT_FALSE(traits.canDiscard);
    }

    TEST(M2PixelShaderTraitsResolverTests, ModShaderSupportsAlphaDiscard)
    {
        const auto traits =
            M2PixelShaderTraitsResolver::resolve(
                PS::Combiners_Mod);

        EXPECT_TRUE(traits.discardAlpha.usesTextureAlpha(0));
        EXPECT_TRUE(traits.performsAlphaDiscard(Blend::Masked));
    }

    TEST(M2PixelShaderTraitsResolverTests, SpecularOnlyTextureIsExcludedFromPreview)
    {
        const auto traits =
            M2PixelShaderTraitsResolver::resolve(
                PS::Combiners_Mod_AddAlpha_Wgt);

        EXPECT_TRUE(
            traits.allCalculationDependencies().usesTexture(1));

        EXPECT_FALSE(
            traits.previewDependencies().usesTexture(1));

        EXPECT_TRUE(traits.specular.usesTextureWeight(1));

        EXPECT_FALSE(
            traits.previewDependencies().usesTextureWeight(1));
    }

    TEST(M2PixelShaderTraitsResolverTests, Shader17UsesRgbForDiscardAlpha)
    {
        const auto traits =
            M2PixelShaderTraitsResolver::resolve(
                PS::Combiners_Mod_AddAlpha_Alpha);

        EXPECT_TRUE(traits.discardAlpha.usesTextureRgb(1));
        EXPECT_TRUE(traits.discardAlpha.usesTextureAlpha(0));
        EXPECT_TRUE(traits.discardAlpha.usesTextureAlpha(1));
    }

    TEST(M2PixelShaderTraitsResolverTests, Shader25RetainsGlowAlphaDependency)
    {
        const auto traits =
            M2PixelShaderTraitsResolver::resolve(
                PS::Combiners_Opaque_Mod2xNA_Alpha_UnshAlpha);

        const auto deps = traits.previewDependencies();

        EXPECT_TRUE(deps.usesTextureAlpha(2));
        EXPECT_FALSE(deps.usesTextureRgb(2));
        EXPECT_TRUE(deps.usesTextureWeight(2));

        EXPECT_TRUE(traits.specular.usesTextureRgb(2));
    }

    TEST(M2PixelShaderTraitsResolverTests, CrossfadeUsesTwoWeights)
    {
        const auto traits =
            M2PixelShaderTraitsResolver::resolve(
                PS::Combiners_Mod_Dual_Crossfade);

        EXPECT_FALSE(traits.diffuse.usesTextureWeight(0));
        EXPECT_TRUE(traits.diffuse.usesTextureWeight(1));
        EXPECT_TRUE(traits.diffuse.usesTextureWeight(2));

        EXPECT_EQ(traits.discardAlpha.textureWeightMask, 0x06u);
    }

    TEST(M2PixelShaderTraitsResolverTests, MaskedCrossfadeUsesFourthTextureAlpha)
    {
        const auto traits =
            M2PixelShaderTraitsResolver::resolve(
                PS::Combiners_Mod_Masked_Dual_Crossfade);

        EXPECT_TRUE(traits.discardAlpha.usesTextureAlpha(3));
        EXPECT_FALSE(traits.diffuse.usesTexture(3));
        EXPECT_EQ(traits.coordinateOutputs[3], 1u);
    }

    TEST(M2PixelShaderTraitsResolverTests, OpaqueCrossfadeDoesNotNeedMaskTexture)
    {
        const auto traits =
            M2PixelShaderTraitsResolver::resolve(
                PS::Combiners_Mod_Masked_Dual_Crossfade);

        const auto deps =
            traits.effectivePreviewDependencies(Blend::Opaque);

        EXPECT_FALSE(deps.usesTexture(3));
        EXPECT_EQ(deps.textureMask(), 0x07u);
    }

    TEST(M2PixelShaderTraitsResolverTests, IllumHasNoDiffuseTextureDependency)
    {
        const auto traits =
            M2PixelShaderTraitsResolver::resolve(PS::Illum);

        EXPECT_TRUE(traits.diffuse.empty());
        EXPECT_TRUE(traits.discardAlpha.usesTextureAlpha(0));
        EXPECT_TRUE(traits.canDiscard);
    }

    TEST(M2PixelShaderTraitsResolverTests, ResolutionIsDeterministic)
    {
        const auto first =
            M2PixelShaderTraitsResolver::resolve(
                PS::Combiners_Mod_Masked_Dual_Crossfade);

        const auto second =
            M2PixelShaderTraitsResolver::resolve(
                PS::Combiners_Mod_Masked_Dual_Crossfade);

        EXPECT_EQ(first, second);
    }

    TEST(M2PixelShaderTraitsResolverTests, ResolvesDesolaceRock)
    {
        const auto selection =
            M2ShaderResolver::resolve(1, 0x0000);

        ASSERT_TRUE(selection.isRecognized());

        const auto traits =
            M2PixelShaderTraitsResolver::resolve(
                selection.pixelShader);

        ASSERT_TRUE(traits.isRecognized());

        const auto deps =
            traits.effectivePreviewDependencies(Blend::Opaque);

        EXPECT_EQ(deps.textureRgbMask, 0x01u);
        EXPECT_EQ(deps.textureAlphaMask, 0u);
        EXPECT_EQ(deps.textureWeightMask, 0u);
    }

    TEST(M2PixelShaderTraitsResolverTests, ResolvesCanopyTreeMaskedBatches)
    {
        const auto selection =
            M2ShaderResolver::resolve(1, 0x0010);

        ASSERT_TRUE(selection.isRecognized());

        const auto traits =
            M2PixelShaderTraitsResolver::resolve(
                selection.pixelShader);

        ASSERT_TRUE(traits.isRecognized());

        const auto deps =
            traits.effectivePreviewDependencies(Blend::Masked);

        EXPECT_EQ(deps.textureRgbMask, 0x01u);
        EXPECT_EQ(deps.textureAlphaMask, 0x01u);
        EXPECT_EQ(deps.textureWeightMask, 0u);

        EXPECT_TRUE(traits.performsAlphaDiscard(Blend::Masked));
    }

    TEST(M2PixelShaderTraitsResolverTests, ResolvesEffectiveCrossfadeCoordinates)
    {
        const auto selection =
            M2ShaderResolver::resolve(3, 0x8014);

        ASSERT_TRUE(selection.isRecognized());

        const auto layout =
            M2VertexCoordinateResolver::resolve(
                selection.vertexShader);

        const auto traits =
            M2PixelShaderTraitsResolver::resolve(
                selection.pixelShader);

        ASSERT_TRUE(layout.isRecognized());
        ASSERT_TRUE(traits.isRecognized());

        EXPECT_EQ(
            traits.pixelShader,
            PS::Combiners_Opaque_Mod2xNA_Alpha_Alpha);

        for (std::size_t i = 0; i < 3; ++i)
        {
            const auto output =
                traits.coordinateOutputs[i];

            ASSERT_LT(output, layout.coordinates.size());

            const auto& coordinate =
                layout.coordinates[output];

            EXPECT_EQ(
                coordinate.source,
                assets::TextureCoordinateSource::UV0);

            EXPECT_EQ(
                coordinate.transformSlot,
                assets::TextureTransformSlot::First);
        }
    }

    TEST(M2PixelShaderTraitsResolverTests, FourthTextureRetainsSecondCoordinate)
    {
        const auto selection =
            M2ShaderResolver::resolve(4, 0x8016);

        ASSERT_TRUE(selection.isRecognized());

        const auto layout =
            M2VertexCoordinateResolver::resolve(
                selection.vertexShader);

        const auto traits =
            M2PixelShaderTraitsResolver::resolve(
                selection.pixelShader);

        ASSERT_TRUE(layout.isRecognized());
        ASSERT_TRUE(traits.isRecognized());

        EXPECT_EQ(
            traits.pixelShader,
            PS::Combiners_Mod_Masked_Dual_Crossfade);

        const auto output = traits.coordinateOutputs[3];

        ASSERT_LT(output, layout.coordinates.size());

        EXPECT_EQ(
            layout.coordinates[output].source,
            assets::TextureCoordinateSource::UV1);

        EXPECT_EQ(
            layout.coordinates[output].transformSlot,
            assets::TextureTransformSlot::Second);
    }

    TEST(M2PixelShaderTraitsResolverTests, UnknownNativeShaderPropagates)
    {
        const auto selection =
            M2ShaderResolver::resolve(2, 0x8024);

        ASSERT_FALSE(selection.isRecognized());

        const auto traits =
            M2PixelShaderTraitsResolver::resolve(
                selection.pixelShader);

        EXPECT_FALSE(traits.isRecognized());
        EXPECT_EQ(traits.pixelShader, PS::Unknown);
    }

    TEST(M2PixelShaderTraitsResolverTests, AllPredefinedShadersHaveKnownTraits)
    {
        for (std::uint16_t i = 0; i < 36; ++i)
        {
            SCOPED_TRACE(i);

            const auto selection =
                M2ShaderResolver::resolve(
                    3,
                    static_cast<std::uint16_t>(0x8000u | i));

            ASSERT_TRUE(selection.isRecognized());

            const auto traits =
                M2PixelShaderTraitsResolver::resolve(
                    selection.pixelShader);

            EXPECT_TRUE(traits.isRecognized());
        }
    }
}