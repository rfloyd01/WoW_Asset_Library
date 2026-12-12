#include <gtest/gtest.h>

#include "wow/rendering/m2/M2PixelShaderTraits.h"

namespace wow::rendering::m2
{
    namespace
    {
        using PS = M2PixelShader;
        using Blend = assets::BlendMode;

        constexpr M2PixelShaderTraits makeKnownTraits()
        {
            return
            {
                PS::Combiners_Mod_AddAlpha_Wgt,
                { 0, 1, 2, 1 },
                { 0x01, 0, 0 },
                { 0, 0x01, 0 },
                { 0x02, 0x02, 0x02 },
                true
            };
        }
    }

    TEST(M2PixelShaderTraitsTests, DefaultIsUnknown)
    {
        const M2PixelShaderTraits traits;

        EXPECT_EQ(traits.pixelShader, PS::Unknown);
        EXPECT_FALSE(traits.isRecognized());
        EXPECT_FALSE(traits.canDiscard);
    }

    TEST(M2PixelShaderTraitsTests, DefaultCoordinatesAreUnknown)
    {
        const M2PixelShaderTraits traits;

        for (const auto output : traits.coordinateOutputs)
        {
            EXPECT_EQ(output, M2UnknownCoordinateOutput);
        }
    }

    TEST(M2PixelShaderTraitsTests, DefaultDependenciesAreEmpty)
    {
        const M2PixelShaderTraits traits;

        EXPECT_TRUE(traits.diffuse.empty());
        EXPECT_TRUE(traits.discardAlpha.empty());
        EXPECT_TRUE(traits.specular.empty());
    }

    TEST(M2PixelShaderTraitsTests, KnownTraitsAreRecognized)
    {
        EXPECT_TRUE(makeKnownTraits().isRecognized());
    }

    TEST(M2PixelShaderTraitsTests, UnknownShaderPreventsRecognition)
    {
        auto traits = makeKnownTraits();

        traits.pixelShader = PS::Unknown;

        EXPECT_FALSE(traits.isRecognized());
    }

    TEST(M2PixelShaderTraitsTests, InvalidCoordinatePreventsRecognition)
    {
        auto traits = makeKnownTraits();

        traits.coordinateOutputs[3] = 3;

        EXPECT_FALSE(traits.isRecognized());
    }

    TEST(M2PixelShaderTraitsTests, InvalidDependenciesPreventRecognition)
    {
        auto traits = makeKnownTraits();

        traits.specular.textureWeightMask = 0x08;

        EXPECT_FALSE(traits.isRecognized());
    }

    TEST(M2PixelShaderTraitsTests, DetectsSpecularCalculation)
    {
        EXPECT_TRUE(makeKnownTraits().calculatesSpecular());
    }

    TEST(M2PixelShaderTraitsTests, DetectsDiscardAlphaCalculation)
    {
        EXPECT_TRUE(makeKnownTraits().calculatesDiscardAlpha());
    }

    TEST(M2PixelShaderTraitsTests, AllDependenciesIncludeSpecular)
    {
        const auto traits = makeKnownTraits();

        const M2ShaderDependencies expected{ 0x03, 0x03, 0x02 };

        EXPECT_EQ(
            traits.allCalculationDependencies(),
            expected);
    }

    TEST(M2PixelShaderTraitsTests, PreviewExcludesSpecular)
    {
        const auto traits = makeKnownTraits();

        const M2ShaderDependencies expected{ 0x01, 0x01, 0 };

        EXPECT_EQ(traits.previewDependencies(), expected);
    }

    TEST(M2PixelShaderTraitsTests, OpaqueDoesNotUseDiscardAlphaForOpacity)
    {
        EXPECT_FALSE(
            makeKnownTraits().usesDiscardAlphaForOpacity(
                Blend::Opaque));
    }

    TEST(M2PixelShaderTraitsTests, MaskedDoesNotUseDiscardAlphaForOpacity)
    {
        EXPECT_FALSE(
            makeKnownTraits().usesDiscardAlphaForOpacity(
                Blend::Masked));
    }

    TEST(M2PixelShaderTraitsTests, BlendedModesUseDiscardAlphaForOpacity)
    {
        constexpr Blend modes[]
        {
            Blend::AlphaBlend,
            Blend::Additive,
            Blend::AlphaAdditive,
            Blend::Modulate,
            Blend::Modulate2x,
            Blend::BlendAdd
        };

        for (const auto mode : modes)
        {
            EXPECT_TRUE(
                makeKnownTraits().usesDiscardAlphaForOpacity(mode));
        }
    }

    TEST(M2PixelShaderTraitsTests, UnknownBlendModeIsNotAssumed)
    {
        EXPECT_FALSE(
            makeKnownTraits().usesDiscardAlphaForOpacity(
                Blend::Unknown));
    }

    TEST(M2PixelShaderTraitsTests, MaskedPerformsAlphaDiscard)
    {
        EXPECT_TRUE(
            makeKnownTraits().performsAlphaDiscard(Blend::Masked));
    }

    TEST(M2PixelShaderTraitsTests, ModulateModesPerformAlphaDiscard)
    {
        const auto traits = makeKnownTraits();

        EXPECT_TRUE(traits.performsAlphaDiscard(Blend::Modulate));
        EXPECT_TRUE(traits.performsAlphaDiscard(Blend::Modulate2x));
    }

    TEST(M2PixelShaderTraitsTests, OtherModesDoNotPerformAlphaDiscard)
    {
        constexpr Blend modes[]
        {
            Blend::Unknown,
            Blend::Opaque,
            Blend::AlphaBlend,
            Blend::Additive,
            Blend::AlphaAdditive,
            Blend::BlendAdd
        };

        for (const auto mode : modes)
        {
            EXPECT_FALSE(
                makeKnownTraits().performsAlphaDiscard(mode));
        }
    }

    TEST(M2PixelShaderTraitsTests, DiscardRequiresShaderSupport)
    {
        auto traits = makeKnownTraits();

        traits.canDiscard = false;

        EXPECT_FALSE(traits.performsAlphaDiscard(Blend::Masked));
        EXPECT_FALSE(traits.performsAlphaDiscard(Blend::Modulate));
        EXPECT_FALSE(traits.performsAlphaDiscard(Blend::Modulate2x));
    }

    TEST(M2PixelShaderTraitsTests, OpaqueDependenciesExcludeDiscardAlpha)
    {
        const auto traits = makeKnownTraits();

        EXPECT_EQ(
            traits.effectivePreviewDependencies(Blend::Opaque),
            traits.diffuse);
    }

    TEST(M2PixelShaderTraitsTests, MaskedDependenciesIncludeDiscardAlpha)
    {
        const auto traits = makeKnownTraits();

        EXPECT_EQ(
            traits.effectivePreviewDependencies(Blend::Masked),
            traits.previewDependencies());
    }

    TEST(M2PixelShaderTraitsTests, BlendedDependenciesIncludeDiscardAlpha)
    {
        const auto traits = makeKnownTraits();

        EXPECT_EQ(
            traits.effectivePreviewDependencies(Blend::AlphaBlend),
            traits.previewDependencies());
    }

    TEST(M2PixelShaderTraitsTests, UnknownBlendPreservesDependencies)
    {
        const auto traits = makeKnownTraits();

        EXPECT_EQ(
            traits.effectivePreviewDependencies(Blend::Unknown),
            traits.previewDependencies());
    }

    TEST(M2PixelShaderTraitsTests, MaskedWithoutDiscardUsesDiffuseOnly)
    {
        auto traits = makeKnownTraits();

        traits.canDiscard = false;

        EXPECT_EQ(
            traits.effectivePreviewDependencies(Blend::Masked),
            traits.diffuse);
    }

    TEST(M2PixelShaderTraitsTests, SupportsCompileTimeEvaluation)
    {
        constexpr auto traits = makeKnownTraits();

        static_assert(traits.isRecognized());
        static_assert(traits.calculatesSpecular());
        static_assert(traits.calculatesDiscardAlpha());
        static_assert(traits.performsAlphaDiscard(Blend::Masked));
        static_assert(traits.previewDependencies().textureMask() == 1);

        SUCCEED();
    }
}