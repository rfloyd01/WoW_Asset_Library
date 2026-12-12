#include <gtest/gtest.h>

#include <array>
#include <cstdint>
#include <span>
#include <vector>

#include "wow/rendering/m2/M2TextureBindingResolver.h"
#include "wow/rendering/m2/M2TextureResolver.h"
#include "wow/rendering/m2/M2ShaderResolver.h"
#include "wow/rendering/m2/M2VertexCoordinateResolver.h"
#include "wow/rendering/m2/M2PixelShaderTraitsResolver.h"
#include "wow/formats/m2/skin/SkinTextureUnit.h"
#include "wow/formats/m2/M2Texture.h"
#include "wow/assets/MaterialState.h"

namespace wow::rendering::m2
{
    namespace
    {
        using Blend = assets::BlendMode;
        using Source = assets::TextureCoordinateSource;
        using Slot = assets::TextureTransformSlot;

        using VS = wow::rendering::m2::M2VertexShader;
        using PS = wow::rendering::m2::M2PixelShader;

        wow::rendering::m2::ResolvedM2Texture makeTexture(
            std::uint32_t fileDataId,
            std::uint32_t flags = 0)
        {
            formats::m2::M2Texture texture;

            texture.flags = flags;

            return wow::rendering::m2::M2TextureResolver::resolve(
                texture,
                fileDataId);
        }

        formats::m2::skin::SkinTextureUnit makeTextureUnit(
            std::uint16_t textureCount,
            std::uint16_t comboIndex = 0,
            std::uint16_t shaderId = 0)
        {
            formats::m2::skin::SkinTextureUnit unit;

            unit.textureCount = textureCount;
            unit.textureComboIndex = comboIndex;
            unit.shaderId = shaderId;

            return unit;
        }

        assets::MaterialState makeMaterial(
            Blend blendMode = Blend::Opaque)
        {
            assets::MaterialState material;

            material.blendMode = blendMode;

            return material;
        }

        core::Result<M2TextureBindingResolution>
            resolveBindings(
                const formats::m2::skin::SkinTextureUnit& unit,
                std::span<const std::uint16_t> lookup,
                std::span<const wow::rendering::m2::ResolvedM2Texture> textures,
                Blend blendMode = Blend::Opaque)
        {
            const auto selection =
                wow::rendering::m2::M2ShaderResolver::resolve(
                    unit.textureCount,
                    unit.shaderId);

            const auto layout =
                wow::rendering::m2::M2VertexCoordinateResolver::resolve(
                    selection.vertexShader);

            const auto traits =
                wow::rendering::m2::M2PixelShaderTraitsResolver::resolve(
                    selection.pixelShader);

            return M2TextureBindingResolver::resolve(
                unit,
                lookup,
                textures,
                makeMaterial(blendMode),
                layout,
                traits);
        }
    }

    TEST(M2TextureBindingResolverTests, ResolvesSingleTexture)
    {
        const std::array<std::uint16_t, 1> lookup{ 0 };

        const std::array textures
        {
            makeTexture(201609)
        };

        const auto result =
            resolveBindings(
                makeTextureUnit(1),
                lookup,
                textures);

        ASSERT_TRUE(result);

        const auto& resolution = result.value();

        ASSERT_EQ(resolution.bindingCount(), 1u);

        const auto& resolved = resolution.bindings[0];

        EXPECT_EQ(resolved.textureLookupIndex, 0u);
        EXPECT_EQ(resolved.textureIndex, 0u);
        EXPECT_EQ(resolved.binding.slot, 0u);

        EXPECT_EQ(
            resolved.binding.reference.fileDataId,
            201609u);

        EXPECT_TRUE(resolution.hasResolvedBindingMetadata());
    }

    TEST(M2TextureBindingResolverTests, FollowsNonIdentityLookup)
    {
        const std::array<std::uint16_t, 1> lookup{ 2 };

        const std::array textures
        {
            makeTexture(100),
            makeTexture(200),
            makeTexture(300)
        };

        const auto result =
            resolveBindings(
                makeTextureUnit(1),
                lookup,
                textures);

        ASSERT_TRUE(result);

        const auto& binding =
            result.value().bindings[0];

        EXPECT_EQ(binding.textureIndex, 2u);
        EXPECT_EQ(binding.binding.reference.fileDataId, 300u);
    }

    TEST(M2TextureBindingResolverTests, HonorsNonzeroComboIndex)
    {
        const std::array<std::uint16_t, 3>
            lookup{ 2, 0, 1 };

        const std::array textures
        {
            makeTexture(100),
            makeTexture(200),
            makeTexture(300)
        };

        const auto result =
            resolveBindings(
                makeTextureUnit(1, 2),
                lookup,
                textures);

        ASSERT_TRUE(result);

        const auto& binding =
            result.value().bindings[0];

        EXPECT_EQ(binding.textureLookupIndex, 2u);
        EXPECT_EQ(binding.textureIndex, 1u);
        EXPECT_EQ(binding.binding.reference.fileDataId, 200u);
    }

    TEST(M2TextureBindingResolverTests, ResolvesMultipleConsecutiveEntries)
    {
        const std::array<std::uint16_t, 3>
            lookup{ 0, 2, 1 };

        const std::array textures
        {
            makeTexture(100),
            makeTexture(200),
            makeTexture(300)
        };

        const auto result =
            resolveBindings(
                makeTextureUnit(2, 1),
                lookup,
                textures);

        ASSERT_TRUE(result);

        const auto& bindings =
            result.value().bindings;

        ASSERT_EQ(bindings.size(), 2u);

        EXPECT_EQ(bindings[0].textureLookupIndex, 1u);
        EXPECT_EQ(bindings[1].textureLookupIndex, 2u);

        EXPECT_EQ(bindings[0].textureIndex, 2u);
        EXPECT_EQ(bindings[1].textureIndex, 1u);

        EXPECT_EQ(bindings[0].binding.slot, 0u);
        EXPECT_EQ(bindings[1].binding.slot, 1u);
    }

    TEST(M2TextureBindingResolverTests, PreservesRepeatedTextureReferences)
    {
        const std::array<std::uint16_t, 2> lookup{ 0, 0 };

        const std::array textures
        {
            makeTexture(100)
        };

        const auto result =
            resolveBindings(
                makeTextureUnit(2),
                lookup,
                textures);

        ASSERT_TRUE(result);

        const auto& bindings =
            result.value().bindings;

        ASSERT_EQ(bindings.size(), 2u);

        EXPECT_EQ(
            bindings[0].binding.reference,
            bindings[1].binding.reference);

        EXPECT_NE(
            bindings[0].binding.slot,
            bindings[1].binding.slot);
    }

    TEST(M2TextureBindingResolverTests, PreservesSamplerState)
    {
        const std::array<std::uint16_t, 1> lookup{ 0 };

        const std::array textures
        {
            makeTexture(100, 3)
        };

        const auto result =
            resolveBindings(
                makeTextureUnit(1),
                lookup,
                textures);

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value().bindings[0].binding.sampler,
            textures[0].sampler);
    }

    TEST(M2TextureBindingResolverTests, PreservesResolvedTextureMetadata)
    {
        const std::array<std::uint16_t, 1> lookup{ 0 };

        const std::array textures
        {
            makeTexture(100, 0x100)
        };

        const auto result =
            resolveBindings(
                makeTextureUnit(1),
                lookup,
                textures);

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value().bindings[0].resolvedTexture,
            textures[0]);
    }

    TEST(M2TextureBindingResolverTests, PreservesNativeTextureUnit)
    {
        auto unit = makeTextureUnit(1);

        unit.textureCoordComboIndex = 4;
        unit.textureWeightComboIndex = 7;
        unit.textureTransformComboIndex = 9;

        const std::array<std::uint16_t, 1> lookup{ 0 };

        const std::array textures
        {
            makeTexture(100)
        };

        const auto result =
            resolveBindings(unit, lookup, textures);

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value().nativeTextureUnit,
            unit);
    }

    TEST(M2TextureBindingResolverTests, RejectsEmptyLookupForDeclaredTexture)
    {
        const std::array textures
        {
            makeTexture(100)
        };

        const auto result =
            resolveBindings(
                makeTextureUnit(1),
                {},
                textures);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::OutOfBounds);
    }

    TEST(M2TextureBindingResolverTests, RejectsComboIndexBeyondLookup)
    {
        const std::array<std::uint16_t, 1> lookup{ 0 };

        const std::array textures
        {
            makeTexture(100)
        };

        const auto result =
            resolveBindings(
                makeTextureUnit(1, 2),
                lookup,
                textures);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::OutOfBounds);
    }

    TEST(M2TextureBindingResolverTests, RejectsComboIndexAtLookupEnd)
    {
        const std::array<std::uint16_t, 1> lookup{ 0 };

        const std::array textures
        {
            makeTexture(100)
        };

        const auto result =
            resolveBindings(
                makeTextureUnit(1, 1),
                lookup,
                textures);

        EXPECT_FALSE(result);
    }

    TEST(M2TextureBindingResolverTests, RejectsIncompleteLookupRange)
    {
        const std::array<std::uint16_t, 2> lookup{ 0, 1 };

        const std::array textures
        {
            makeTexture(100),
            makeTexture(200)
        };

        const auto result =
            resolveBindings(
                makeTextureUnit(2, 1),
                lookup,
                textures);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::OutOfBounds);
    }

    TEST(M2TextureBindingResolverTests, RejectsInvalidTextureIndex)
    {
        const std::array<std::uint16_t, 1> lookup{ 5 };

        const std::array textures
        {
            makeTexture(100)
        };

        const auto result =
            resolveBindings(
                makeTextureUnit(1),
                lookup,
                textures);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::OutOfBounds);
    }

    TEST(M2TextureBindingResolverTests, RejectsMissingTextureDescriptors)
    {
        const std::array<std::uint16_t, 1> lookup{ 0 };

        const auto result =
            resolveBindings(
                makeTextureUnit(1),
                lookup,
                {});

        EXPECT_FALSE(result);
    }

    TEST(M2TextureBindingResolverTests, RejectsInvalidLaterTextureIndex)
    {
        const std::array<std::uint16_t, 2> lookup{ 0, 5 };

        const std::array textures
        {
            makeTexture(100)
        };

        const auto result =
            resolveBindings(
                makeTextureUnit(2),
                lookup,
                textures);

        EXPECT_FALSE(result);
    }

    TEST(M2TextureBindingResolverTests, RejectsMoreThanFourTextures)
    {
        const auto result =
            resolveBindings(
                makeTextureUnit(5),
                {},
                {});

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::UnsupportedFormat);
    }

    TEST(M2TextureBindingResolverTests, EmptyTextureRangeIgnoresComboIndex)
    {
        const auto result =
            resolveBindings(
                makeTextureUnit(0, 65535),
                {},
                {});

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value().bindingCount(), 0u);
    }

    TEST(M2TextureBindingResolverTests, MaximumComboIndexDoesNotWrap)
    {
        const std::array<std::uint16_t, 1> lookup{ 0 };

        const std::array textures
        {
            makeTexture(100)
        };

        const auto result =
            resolveBindings(
                makeTextureUnit(2, 65535),
                lookup,
                textures);

        EXPECT_FALSE(result);
    }

    TEST(M2TextureBindingResolverTests, ResolvesFirstUvChannel)
    {
        const std::array<std::uint16_t, 1> lookup{ 0 };

        const std::array textures
        {
            makeTexture(100)
        };

        const auto result =
            resolveBindings(
                makeTextureUnit(1),
                lookup,
                textures);

        ASSERT_TRUE(result);

        const auto& coordinates =
            result.value().bindings[0].binding.coordinates;

        EXPECT_EQ(coordinates.source, Source::UV0);
        EXPECT_EQ(coordinates.transformSlot, Slot::First);
    }

    TEST(M2TextureBindingResolverTests, ResolvesSecondUvChannel)
    {
        const std::array<std::uint16_t, 1> lookup{ 0 };

        const std::array textures
        {
            makeTexture(100)
        };

        const auto result =
            resolveBindings(
                makeTextureUnit(1, 0, 0x4000),
                lookup,
                textures);

        ASSERT_TRUE(result);

        const auto& coordinates =
            result.value().bindings[0].binding.coordinates;

        EXPECT_EQ(coordinates.source, Source::UV1);
        EXPECT_EQ(coordinates.transformSlot, Slot::Second);
    }

    TEST(M2TextureBindingResolverTests, ResolvesEnvironmentCoordinates)
    {
        const std::array<std::uint16_t, 1> lookup{ 0 };

        const std::array textures
        {
            makeTexture(100)
        };

        const auto result =
            resolveBindings(
                makeTextureUnit(1, 0, 0x0080),
                lookup,
                textures);

        ASSERT_TRUE(result);

        const auto& coordinates =
            result.value().bindings[0].binding.coordinates;

        EXPECT_EQ(coordinates.source, Source::Environment);
        EXPECT_EQ(coordinates.transformSlot, Slot::None);
    }

    TEST(M2TextureBindingResolverTests, ResolvesOpaqueTextureUsage)
    {
        const std::array<std::uint16_t, 1> lookup{ 0 };

        const std::array textures
        {
            makeTexture(100)
        };

        const auto result =
            resolveBindings(
                makeTextureUnit(1),
                lookup,
                textures,
                Blend::Opaque);

        ASSERT_TRUE(result);

        const auto& binding =
            result.value().bindings[0].binding;

        EXPECT_TRUE(binding.diffuseUsage.rgb);
        EXPECT_FALSE(binding.diffuseUsage.alpha);

        EXPECT_TRUE(result.value().effectivePreviewDependencies.usesTextureRgb(binding.slot));
        EXPECT_FALSE(result.value().effectivePreviewDependencies.usesTextureAlpha(binding.slot));
    }

    TEST(M2TextureBindingResolverTests, ResolvesMaskedTextureUsage)
    {
        const std::array<std::uint16_t, 1> lookup{ 0 };

        const std::array textures
        {
            makeTexture(100)
        };

        const auto result =
            resolveBindings(
                makeTextureUnit(1, 0, 16),
                lookup,
                textures,
                Blend::Masked);

        ASSERT_TRUE(result);

        const auto& binding =
            result.value().bindings[0].binding;

        EXPECT_TRUE(binding.diffuseUsage.rgb);
        EXPECT_TRUE(binding.discardAlphaUsage.alpha);

        EXPECT_TRUE(result.value().effectivePreviewDependencies.usesTextureRgb(binding.slot));
        EXPECT_TRUE(result.value().effectivePreviewDependencies.usesTextureAlpha(binding.slot));
    }

    TEST(M2TextureBindingResolverTests, OpaqueBlendExcludesDiscardAlpha)
    {
        const std::array<std::uint16_t, 1> lookup{ 0 };

        const std::array textures
        {
            makeTexture(100)
        };

        const auto result =
            resolveBindings(
                makeTextureUnit(1, 0, 16),
                lookup,
                textures,
                Blend::Opaque);

        ASSERT_TRUE(result);

        const auto& binding =
            result.value().bindings[0].binding;

        EXPECT_TRUE(binding.discardAlphaUsage.alpha);
        EXPECT_FALSE(result.value().effectivePreviewDependencies.usesTextureAlpha(binding.slot));
    }

    TEST(M2TextureBindingResolverTests, PreservesSpecularOnlyTexture)
    {
        const std::array<std::uint16_t, 2> lookup{ 0, 1 };

        const std::array textures
        {
            makeTexture(100),
            makeTexture(200)
        };

        const auto result =
            resolveBindings(
                makeTextureUnit(2, 0, 0x8001),
                lookup,
                textures);

        ASSERT_TRUE(result);

        const auto& bindings =
            result.value().bindings;

        ASSERT_EQ(bindings.size(), 2u);

        EXPECT_TRUE(bindings[1].binding.specularUsage.rgb);
        EXPECT_TRUE(bindings[1].binding.specularUsage.alpha);

        EXPECT_TRUE(
            bindings[1].binding.isUsedByCalculations());

        EXPECT_FALSE(
            result.value().effectivePreviewDependencies.usesTexture(bindings[1].binding.slot));
    }

    TEST(M2TextureBindingResolverTests, AppliesPixelCoordinateOverrides)
    {
        const std::array<std::uint16_t, 3>
            lookup{ 0, 1, 2 };

        const std::array textures
        {
            makeTexture(100),
            makeTexture(200),
            makeTexture(300)
        };

        const auto result =
            resolveBindings(
                makeTextureUnit(3, 0, 0x8014),
                lookup,
                textures);

        ASSERT_TRUE(result);

        const auto& bindings =
            result.value().bindings;

        ASSERT_EQ(bindings.size(), 3u);

        for (const auto& binding : bindings)
        {
            EXPECT_EQ(
                binding.binding.coordinates.source,
                Source::UV0);

            EXPECT_EQ(
                binding.binding.coordinates.transformSlot,
                Slot::First);
        }
    }

    TEST(M2TextureBindingResolverTests, ResolvesFourthTextureMask)
    {
        const std::array<std::uint16_t, 4>
            lookup{ 0, 1, 2, 3 };

        const std::array textures
        {
            makeTexture(100),
            makeTexture(200),
            makeTexture(300),
            makeTexture(400)
        };

        const auto result =
            resolveBindings(
                makeTextureUnit(4, 0, 0x8016),
                lookup,
                textures,
                Blend::Masked);

        ASSERT_TRUE(result);

        const auto& bindings =
            result.value().bindings;

        ASSERT_EQ(bindings.size(), 4u);

        const auto& mask = bindings[3].binding;

        EXPECT_EQ(mask.coordinates.source, Source::UV1);
        EXPECT_EQ(mask.coordinates.transformSlot, Slot::Second);

        EXPECT_FALSE(result.value().effectivePreviewDependencies.usesTextureRgb(mask.slot));
        EXPECT_TRUE(result.value().effectivePreviewDependencies.usesTextureAlpha(mask.slot));
    }

    TEST(M2TextureBindingResolverTests, PreservesUnusedDeclaredTexture)
    {
        const std::array<std::uint16_t, 2> lookup{ 0, 1 };

        const std::array textures
        {
            makeTexture(100),
            makeTexture(200)
        };

        // Table entry 32 selects the opaque
        // single-texture pixel shader.
        const auto result =
            resolveBindings(
                makeTextureUnit(2, 0, 0x8020),
                lookup,
                textures);

        ASSERT_TRUE(result);

        const auto& bindings =
            result.value().bindings;

        ASSERT_EQ(bindings.size(), 2u);

        EXPECT_FALSE(
            bindings[1].binding.isUsedByCalculations());

        EXPECT_FALSE(
            result.value().effectivePreviewDependencies.usesTexture(bindings[1].binding.slot));
    }

    TEST(M2TextureBindingResolverTests, PreservesUnknownShaderBindings)
    {
        const std::array<std::uint16_t, 1> lookup{ 0 };

        const std::array textures
        {
            makeTexture(100)
        };

        const auto result =
            resolveBindings(
                makeTextureUnit(1, 0, 0x8024),
                lookup,
                textures);

        ASSERT_TRUE(result);

        const auto& resolution = result.value();

        EXPECT_FALSE(resolution.hasRecognizedShaders());
        EXPECT_FALSE(resolution.hasResolvedBindingMetadata());

        ASSERT_EQ(resolution.bindingCount(), 1u);

        EXPECT_TRUE(
            resolution.bindings[0].binding.hasTextureIdentity());

        EXPECT_FALSE(
            resolution.bindings[0].binding.hasKnownCoordinates());
    }

    TEST(M2TextureBindingResolverTests, UnknownBlendModePreventsCompleteResolution)
    {
        const std::array<std::uint16_t, 1> lookup{ 0 };

        const std::array textures
        {
            makeTexture(100)
        };

        const auto result =
            resolveBindings(
                makeTextureUnit(1),
                lookup,
                textures,
                Blend::Unknown);

        ASSERT_TRUE(result);

        EXPECT_FALSE(result.value().blendModeRecognized);
        EXPECT_FALSE(result.value().hasResolvedBindingMetadata());
    }

    TEST(M2TextureBindingResolverTests, PreservesReplaceableTexture)
    {
        formats::m2::M2Texture texture;

        texture.type = 1;

        const std::array textures
        {
            wow::rendering::m2::M2TextureResolver::resolve(texture)
        };

        const std::array<std::uint16_t, 1> lookup{ 0 };

        const auto result =
            resolveBindings(
                makeTextureUnit(1),
                lookup,
                textures);

        ASSERT_TRUE(result);

        ASSERT_EQ(result.value().bindingCount(), 1u);

        EXPECT_TRUE(
            result.value().bindings[0]
            .resolvedTexture.isReplaceable());

        EXPECT_FALSE(result.value().hasResolvedBindingMetadata());
    }

    TEST(M2TextureBindingResolverTests, ReportsUndeclaredTextureDependency)
    {
        const std::array<std::uint16_t, 3>
            lookup{ 0, 1, 2 };

        const std::array textures
        {
            makeTexture(100),
            makeTexture(200),
            makeTexture(300)
        };

        // Shader 28 requires a fourth texture for
        // its discard alpha calculation.
        const auto result =
            resolveBindings(
                makeTextureUnit(3, 0, 0x8016),
                lookup,
                textures,
                Blend::Masked);

        ASSERT_TRUE(result);

        const auto& resolution = result.value();

        EXPECT_EQ(
            resolution.undeclaredCalculationTextureMask,
            0x08u);

        EXPECT_EQ(
            resolution.undeclaredPreviewTextureMask,
            0x08u);

        EXPECT_FALSE(resolution.hasResolvedBindingMetadata());
    }

    TEST(M2TextureBindingResolverTests, DistinguishesCalculationAndPreviewDependencies)
    {
        const std::array<std::uint16_t, 3>
            lookup{ 0, 1, 2 };

        const std::array textures
        {
            makeTexture(100),
            makeTexture(200),
            makeTexture(300)
        };

        const auto result =
            resolveBindings(
                makeTextureUnit(3, 0, 0x8016),
                lookup,
                textures,
                Blend::Opaque);

        ASSERT_TRUE(result);

        const auto& resolution = result.value();

        EXPECT_TRUE(
            resolution.hasUndeclaredCalculationTextures());

        EXPECT_FALSE(
            resolution.hasUndeclaredPreviewTextures());

        EXPECT_EQ(
            resolution.undeclaredCalculationTextureMask,
            0x08u);

        EXPECT_EQ(
            resolution.undeclaredPreviewTextureMask,
            0u);
    }

    TEST(M2TextureBindingResolverTests, UnknownTextureFlagsPreventCompleteResolution)
    {
        const std::array<std::uint16_t, 1> lookup{ 0 };

        const std::array textures
        {
            makeTexture(100, 0x100)
        };

        const auto result =
            resolveBindings(
                makeTextureUnit(1),
                lookup,
                textures);

        ASSERT_TRUE(result);

        EXPECT_FALSE(result.value().hasResolvedBindingMetadata());
    }

    TEST(M2TextureBindingResolverTests, MissingTextureIdentityPreventsCompleteResolution)
    {
        const std::array<std::uint16_t, 1> lookup{ 0 };

        const std::array textures
        {
            wow::rendering::m2::M2TextureResolver::resolve(
                formats::m2::M2Texture{})
        };

        const auto result =
            resolveBindings(
                makeTextureUnit(1),
                lookup,
                textures);

        ASSERT_TRUE(result);

        EXPECT_FALSE(result.value().hasResolvedBindingMetadata());
    }

    TEST(M2TextureBindingResolverTests, ResolvesDesolaceRock)
    {
        const std::array<std::uint16_t, 1> lookup{ 0 };

        const std::array textures
        {
            makeTexture(201609, 3)
        };

        const auto result =
            resolveBindings(
                makeTextureUnit(1, 0, 0),
                lookup,
                textures,
                Blend::Opaque);

        ASSERT_TRUE(result);

        const auto& resolution = result.value();

        ASSERT_TRUE(resolution.hasResolvedBindingMetadata());
        ASSERT_EQ(resolution.bindingCount(), 1u);

        const auto& binding =
            resolution.bindings[0].binding;

        EXPECT_EQ(binding.reference.fileDataId, 201609u);

        EXPECT_EQ(
            binding.sampler.addressU,
            assets::TextureAddressMode::Repeat);

        EXPECT_EQ(
            binding.sampler.addressV,
            assets::TextureAddressMode::Repeat);

        EXPECT_EQ(binding.coordinates.source, Source::UV0);
        EXPECT_EQ(binding.coordinates.transformSlot, Slot::First);

        EXPECT_TRUE(result.value().effectivePreviewDependencies.usesTextureRgb(binding.slot));
        EXPECT_FALSE(result.value().effectivePreviewDependencies.usesTextureAlpha(binding.slot));
    }

    TEST(M2TextureBindingResolverTests, ResolvesAllCanopyTreeBatches)
    {
        const std::array<std::uint16_t, 3>
            lookup{ 0, 1, 2 };

        const std::array textures
        {
            makeTexture(190374),
            makeTexture(190416),
            makeTexture(191272)
        };

        constexpr std::array<std::uint16_t, 4>
            comboIndices{ 0, 1, 2, 0 };

        constexpr std::array<std::uint16_t, 4>
            shaderIds{ 0, 16, 16, 16 };

        constexpr std::array<std::uint32_t, 4>
            expectedIds{ 190374, 190416, 191272, 190374 };

        for (std::size_t i = 0; i < 4; ++i)
        {
            SCOPED_TRACE(i);

            const auto result =
                resolveBindings(
                    makeTextureUnit(
                        1,
                        comboIndices[i],
                        shaderIds[i]),
                    lookup,
                    textures,
                    i == 0
                    ? Blend::Opaque
                    : Blend::Masked);

            ASSERT_TRUE(result);

            const auto& resolution = result.value();

            ASSERT_TRUE(resolution.hasResolvedBindingMetadata());
            ASSERT_EQ(resolution.bindingCount(), 1u);

            const auto& binding =
                resolution.bindings[0].binding;

            EXPECT_EQ(
                binding.reference.fileDataId,
                expectedIds[i]);

            EXPECT_EQ(
                binding.sampler.addressU,
                assets::TextureAddressMode::Clamp);

            EXPECT_EQ(
                binding.sampler.addressV,
                assets::TextureAddressMode::Clamp);

            EXPECT_EQ(binding.coordinates.source, Source::UV0);

            EXPECT_TRUE(result.value().effectivePreviewDependencies.usesTextureRgb(binding.slot));

            EXPECT_EQ(
                result.value().effectivePreviewDependencies.usesTextureAlpha(binding.slot),
                i != 0);
        }
    }

    TEST(M2TextureBindingResolverTests, SharedTextureCanHaveDifferentUsage)
    {
        const std::array<std::uint16_t, 1> lookup{ 0 };

        const std::array textures
        {
            makeTexture(190374)
        };

        const auto opaque =
            resolveBindings(
                makeTextureUnit(1, 0, 0),
                lookup,
                textures,
                Blend::Opaque);

        const auto masked =
            resolveBindings(
                makeTextureUnit(1, 0, 16),
                lookup,
                textures,
                Blend::Masked);

        ASSERT_TRUE(opaque);
        ASSERT_TRUE(masked);

        const auto& first =
            opaque.value().bindings[0].binding;

        const auto& second =
            masked.value().bindings[0].binding;

        EXPECT_EQ(first.reference, second.reference);
        EXPECT_EQ(first.sampler, second.sampler);
        EXPECT_EQ(first.coordinates, second.coordinates);

        EXPECT_NE(
            opaque.value().effectivePreviewDependencies,
            masked.value().effectivePreviewDependencies);
    }
}
