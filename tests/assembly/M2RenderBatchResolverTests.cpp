#include "wow/assets/PreviewPolicy.h"
#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

#include "wow/assets/MeshSection.h"
#include "wow/assets/BlendMode.h"
#include "wow/assets/TextureSamplerState.h"
#include "wow/assets/TextureCoordinateBinding.h"

#include "wow/formats/m2/M2Material.h"
#include "wow/formats/m2/M2Texture.h"
#include "wow/formats/m2/skin/SkinTextureUnit.h"

#include "wow/rendering/m2/M2MaterialResolver.h"
#include "wow/rendering/m2/M2TextureResolver.h"
#include "wow/assembly/M2RenderBatchResolver.h"

namespace wow::assembly
{
    namespace
    {
        wow::rendering::m2::ResolvedM2Material makeMaterial(
            std::uint16_t flags = 0,
            std::uint16_t blendMode = 0)
        {
            formats::m2::M2Material material;

            material.flags = flags;
            material.blendingMode = blendMode;

            return wow::rendering::m2::M2MaterialResolver::resolve(
                material);
        }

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

        formats::m2::skin::SkinTextureUnit makeUnit(
            std::uint16_t sectionIndex = 0,
            std::uint16_t materialIndex = 0,
            std::uint16_t textureComboIndex = 0,
            std::uint16_t shaderId = 0,
            std::uint16_t textureCount = 1)
        {
            formats::m2::skin::SkinTextureUnit unit;

            unit.skinSectionIndex = sectionIndex;
            unit.materialIndex = materialIndex;
            unit.textureComboIndex = textureComboIndex;
            unit.shaderId = shaderId;
            unit.textureCount = textureCount;

            return unit;
        }

        struct TestModel
        {
            std::vector<assets::MeshSection> sections
            {
                { 0, 6 },
                { 6, 9 }
            };

            std::vector<wow::rendering::m2::ResolvedM2Material> materials
            {
                makeMaterial(),
                makeMaterial(4, 1)
            };

            std::vector<std::uint16_t> textureLookup
            {
                0, 1
            };

            std::vector<wow::rendering::m2::ResolvedM2Texture> textures
            {
                makeTexture(100, 3),
                makeTexture(200)
            };

            core::Result<M2RenderBatchDraft> resolve(
                const formats::m2::skin::SkinTextureUnit& unit,
                std::size_t batchIndex = 0) const
            {
                return M2RenderBatchResolver::resolve(
                    batchIndex,
                    unit,
                    sections,
                    materials,
                    textureLookup,
                    textures);
            }

            core::Result<std::vector<M2RenderBatchDraft>>
                resolveAll(
                    std::span<
                    const formats::m2::skin::SkinTextureUnit>
                    units) const
            {
                return M2RenderBatchResolver::resolveAll(
                    units,
                    sections,
                    materials,
                    textureLookup,
                    textures);
            }
        };
    }

    TEST(M2RenderBatchResolverTests, ResolvesSingleBatch)
    {
        const TestModel model;

        const auto result =
            model.resolve(makeUnit());

        ASSERT_TRUE(result);

        EXPECT_TRUE(result.value().hasResolvedRenderingMetadata());

        EXPECT_EQ(
            result.value().batch.sectionIndex,
            0u);

        EXPECT_EQ(
            result.value().batch.textureBindingCount(),
            1u);
    }

    TEST(M2RenderBatchResolverTests, PreservesNativeBatchIndex)
    {
        const TestModel model;

        const auto result =
            model.resolve(makeUnit(), 7);

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value().nativeBatchIndex,
            7u);
    }

    TEST(M2RenderBatchResolverTests, ResolvesNonzeroSection)
    {
        const TestModel model;

        const auto result =
            model.resolve(makeUnit(1));

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value().batch.sectionIndex,
            1u);
    }

    TEST(M2RenderBatchResolverTests, ResolvesNonzeroMaterial)
    {
        const TestModel model;

        const auto result =
            model.resolve(makeUnit(0, 1));

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value().nativeMaterialIndex(),
            1u);

        EXPECT_EQ(
            result.value().batch.material.state.blendMode,
            assets::BlendMode::Masked);

        EXPECT_TRUE(result.value().batch.material.state.twoSided);
    }

    TEST(M2RenderBatchResolverTests, PreservesResolvedMaterial)
    {
        const TestModel model;

        const auto result =
            model.resolve(makeUnit(0, 1));

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value().resolvedMaterial,
            model.materials[1]);
    }

    TEST(M2RenderBatchResolverTests, ResolvesTextureCombo)
    {
        const TestModel model;

        const auto result =
            model.resolve(makeUnit(0, 0, 1));

        ASSERT_TRUE(result);

        ASSERT_EQ(
            result.value().batch.textureBindingCount(),
            1u);

        EXPECT_EQ(
            result.value().batch.material.textureBindings[0]
            .reference.fileDataId,
            200u);
    }

    TEST(M2RenderBatchResolverTests, ResolvesShaderSelection)
    {
        const TestModel model;

        const auto result =
            model.resolve(makeUnit(0, 1, 0, 16));

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value().shaderSelection.vertexShader,
            wow::rendering::m2::M2VertexShader::Diffuse_T1);

        EXPECT_EQ(
            result.value().shaderSelection.pixelShader,
            wow::rendering::m2::M2PixelShader::Combiners_Mod);
    }

    TEST(M2RenderBatchResolverTests, ResolvesCoordinateLayout)
    {
        const TestModel model;

        const auto result =
            model.resolve(makeUnit());

        ASSERT_TRUE(result);

        EXPECT_TRUE(
            result.value().coordinateLayout.isRecognized());

        EXPECT_EQ(
            result.value().coordinateLayout
            .coordinates[0].source,
            assets::TextureCoordinateSource::UV0);
    }

    TEST(M2RenderBatchResolverTests, ResolvesPixelShaderTraits)
    {
        const TestModel model;

        const auto result =
            model.resolve(makeUnit(0, 1, 0, 16));

        ASSERT_TRUE(result);

        EXPECT_TRUE(
            result.value().pixelTraits.isRecognized());

        EXPECT_TRUE(
            result.value().pixelTraits.canDiscard);
    }

    TEST(M2RenderBatchResolverTests, CopiesResolvedTextureBindings)
    {
        const TestModel model;

        const auto result =
            model.resolve(makeUnit());

        ASSERT_TRUE(result);

        const auto& resolved = result.value();

        ASSERT_EQ(
            resolved.batch.textureBindingCount(),
            1u);

        ASSERT_EQ(
            resolved.textureResolution.bindingCount(),
            1u);

        EXPECT_EQ(
            resolved.batch.material.textureBindings[0],
            resolved.textureResolution.bindings[0]
            .binding);
    }

    TEST(M2RenderBatchResolverTests, PreservesNativeTextureUnit)
    {
        const TestModel model;

        auto unit = makeUnit();

        unit.flags = 16;
        unit.priority = -3;
        unit.materialLayer = 2;
        unit.textureWeightComboIndex = 5;

        const auto result = model.resolve(unit);

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value().nativeTextureUnit(),
            unit);

        EXPECT_EQ(result.value().priority(), -3);
        EXPECT_EQ(result.value().materialLayer(), 2u);
    }

    TEST(M2RenderBatchResolverTests, RejectsInvalidSection)
    {
        const TestModel model;

        const auto result =
            model.resolve(makeUnit(2));

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::OutOfBounds);
    }

    TEST(M2RenderBatchResolverTests, RejectsEmptySections)
    {
        TestModel model;

        model.sections.clear();

        EXPECT_FALSE(model.resolve(makeUnit()));
    }

    TEST(M2RenderBatchResolverTests, RejectsInvalidMaterial)
    {
        const TestModel model;

        const auto result =
            model.resolve(makeUnit(0, 2));

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::OutOfBounds);
    }

    TEST(M2RenderBatchResolverTests, RejectsEmptyMaterials)
    {
        TestModel model;

        model.materials.clear();

        EXPECT_FALSE(model.resolve(makeUnit()));
    }

    TEST(M2RenderBatchResolverTests, PropagatesInvalidTextureLookup)
    {
        const TestModel model;

        const auto result =
            model.resolve(makeUnit(0, 0, 2));

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::OutOfBounds);
    }

    TEST(M2RenderBatchResolverTests, PropagatesInvalidTextureIndex)
    {
        TestModel model;

        model.textureLookup[0] = 100;

        const auto result =
            model.resolve(makeUnit());

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::OutOfBounds);
    }

    TEST(M2RenderBatchResolverTests, PropagatesUnsupportedTextureCount)
    {
        const TestModel model;

        const auto result =
            model.resolve(makeUnit(0, 0, 0, 0, 5));

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::UnsupportedFormat);
    }

    TEST(M2RenderBatchResolverTests, ErrorIdentifiesNativeBatch)
    {
        const TestModel model;

        const auto result =
            model.resolve(makeUnit(0, 0, 5), 17);

        ASSERT_FALSE(result);

        EXPECT_NE(
            result.error().message.find("batch 17"),
            std::string::npos);
    }

    TEST(M2RenderBatchResolverTests, PreservesUnknownShader)
    {
        const TestModel model;

        const auto result =
            model.resolve(makeUnit(0, 0, 0, 0x8024));

        ASSERT_TRUE(result);

        EXPECT_FALSE(
            result.value().hasResolvedRenderingMetadata());

        EXPECT_FALSE(
            result.value().shaderSelection.isRecognized());

        EXPECT_EQ(
            result.value().batch.textureBindingCount(),
            1u);
    }

    TEST(M2RenderBatchResolverTests, PreservesUnknownBlendMode)
    {
        TestModel model;

        model.materials[0] = makeMaterial(0, 255);

        const auto result =
            model.resolve(makeUnit());

        ASSERT_TRUE(result);

        EXPECT_FALSE(
            result.value().hasResolvedRenderingMetadata());

        EXPECT_EQ(
            result.value().batch.material.state.blendMode,
            assets::BlendMode::Unknown);
    }

    TEST(M2RenderBatchResolverTests, PreservesUnknownMaterialFlags)
    {
        TestModel model;

        model.materials[0] = makeMaterial(0x8000, 0);

        const auto result =
            model.resolve(makeUnit());

        ASSERT_TRUE(result);

        EXPECT_FALSE(
            result.value().hasResolvedRenderingMetadata());

        EXPECT_TRUE(
            result.value().resolvedMaterial.hasUnknownFlags());
    }

    TEST(M2RenderBatchResolverTests, PreservesUnresolvedTexture)
    {
        TestModel model;

        formats::m2::M2Texture texture;

        texture.type = 1;

        model.textures[0] =
            wow::rendering::m2::M2TextureResolver::resolve(texture);

        const auto result =
            model.resolve(makeUnit());

        ASSERT_TRUE(result);

        EXPECT_FALSE(
            result.value().hasResolvedRenderingMetadata());
    }

    TEST(M2RenderBatchResolverTests, PreservesUndeclaredTextureDependency)
    {
        TestModel model;

        const auto result =
            model.resolve(makeUnit(0, 0, 0, 0x8000));

        ASSERT_TRUE(result);

        EXPECT_TRUE(
            result.value().textureResolution
            .hasUndeclaredCalculationTextures());

        EXPECT_FALSE(
            result.value().hasResolvedRenderingMetadata());
    }

    TEST(M2RenderBatchResolverTests, ResolvesEmptyCollection)
    {
        const TestModel model;

        const auto result =
            model.resolveAll({});

        ASSERT_TRUE(result);

        EXPECT_TRUE(result.value().empty());
    }

    TEST(M2RenderBatchResolverTests, ResolvesMultipleBatches)
    {
        const TestModel model;

        const std::array units
        {
            makeUnit(0, 0, 0, 0),
            makeUnit(1, 1, 1, 16)
        };

        const auto result =
            model.resolveAll(units);

        ASSERT_TRUE(result);
        ASSERT_EQ(result.value().size(), 2u);

        EXPECT_TRUE(result.value()[0].hasResolvedRenderingMetadata());
        EXPECT_TRUE(result.value()[1].hasResolvedRenderingMetadata());
    }

    TEST(M2RenderBatchResolverTests, PreservesNativeBatchOrder)
    {
        const TestModel model;

        const std::array units
        {
            makeUnit(1, 1, 1, 16),
            makeUnit(0, 0, 0, 0)
        };

        const auto result =
            model.resolveAll(units);

        ASSERT_TRUE(result);
        ASSERT_EQ(result.value().size(), 2u);

        EXPECT_EQ(
            result.value()[0].batch.sectionIndex,
            1u);

        EXPECT_EQ(
            result.value()[1].batch.sectionIndex,
            0u);

        EXPECT_EQ(result.value()[0].nativeBatchIndex, 0u);
        EXPECT_EQ(result.value()[1].nativeBatchIndex, 1u);
    }

    TEST(M2RenderBatchResolverTests, AllowsMultipleBatchesPerSection)
    {
        const TestModel model;

        const std::array units
        {
            makeUnit(0, 0, 0, 0),
            makeUnit(0, 1, 1, 16)
        };

        const auto result =
            model.resolveAll(units);

        ASSERT_TRUE(result);
        ASSERT_EQ(result.value().size(), 2u);

        const auto& first = result.value()[0].batch;
        const auto& second = result.value()[1].batch;

        EXPECT_EQ(first.sectionIndex, second.sectionIndex);
        EXPECT_NE(first.material, second.material);
    }

    TEST(M2RenderBatchResolverTests, AllowsUnreferencedSections)
    {
        const TestModel model;

        const std::array units
        {
            makeUnit(0)
        };

        const auto result =
            model.resolveAll(units);

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value().size(), 1u);
        EXPECT_EQ(model.sections.size(), 2u);
    }

    TEST(M2RenderBatchResolverTests, PreservesMaterialLayers)
    {
        const TestModel model;

        auto first = makeUnit(0);
        auto second = makeUnit(0);

        first.materialLayer = 2;
        second.materialLayer = 0;

        const std::array units{ first, second };

        const auto result =
            model.resolveAll(units);

        ASSERT_TRUE(result);
        ASSERT_EQ(result.value().size(), 2u);

        EXPECT_EQ(result.value()[0].materialLayer(), 2u);
        EXPECT_EQ(result.value()[1].materialLayer(), 0u);
    }

    TEST(M2RenderBatchResolverTests, AllowsIncompleteBatchInCollection)
    {
        const TestModel model;

        const std::array units
        {
            makeUnit(),
            makeUnit(0, 0, 0, 0x8024)
        };

        const auto result =
            model.resolveAll(units);

        ASSERT_TRUE(result);
        ASSERT_EQ(result.value().size(), 2u);

        EXPECT_TRUE(result.value()[0].hasResolvedRenderingMetadata());
        EXPECT_FALSE(result.value()[1].hasResolvedRenderingMetadata());
    }

    TEST(M2RenderBatchResolverTests, FailsCollectionOnInvalidLaterBatch)
    {
        const TestModel model;

        const std::array units
        {
            makeUnit(),
            makeUnit(99)
        };

        const auto result =
            model.resolveAll(units);

        ASSERT_FALSE(result);

        EXPECT_NE(
            result.error().message.find("batch 1"),
            std::string::npos);
    }

    TEST(M2RenderBatchResolverTests, ResolvesDesolaceRock)
    {
        TestModel model;

        model.sections = { { 0, 948 } };

        model.materials =
        {
            makeMaterial(0, 0)
        };

        model.textureLookup = { 0 };

        model.textures =
        {
            makeTexture(201609, 3)
        };

        const std::array units
        {
            makeUnit(0, 0, 0, 0)
        };

        const auto result =
            model.resolveAll(units);

        ASSERT_TRUE(result);
        ASSERT_EQ(result.value().size(), 1u);

        const auto& resolved = result.value()[0];
        const auto& batch = resolved.batch;

        EXPECT_TRUE(resolved.hasResolvedRenderingMetadata());

        EXPECT_EQ(batch.sectionIndex, 0u);

        EXPECT_EQ(
            model.sections[batch.sectionIndex]
            .triangleCount(),
            316u);

        EXPECT_EQ(
            batch.material.state.blendMode,
            assets::BlendMode::Opaque);

        EXPECT_FALSE(batch.material.state.twoSided);

        ASSERT_EQ(batch.textureBindingCount(), 1u);

        const auto& texture =
            batch.material.textureBindings[0];

        EXPECT_EQ(
            texture.reference.fileDataId,
            201609u);

        EXPECT_EQ(
            texture.sampler.addressU,
            assets::TextureAddressMode::Repeat);

        EXPECT_EQ(
            texture.sampler.addressV,
            assets::TextureAddressMode::Repeat);

        EXPECT_TRUE(assets::PreviewPolicy::effectiveUsage(batch.material, texture).rgb);
        EXPECT_FALSE(assets::PreviewPolicy::effectiveUsage(batch.material, texture).alpha);
    }

    TEST(M2RenderBatchResolverTests, ResolvesCanopyTree)
    {
        TestModel model;

        model.sections =
        {
            { 0,   270 },
            { 270, 198 },
            { 468, 12  },
            { 480, 45  }
        };

        model.materials =
        {
            makeMaterial(0, 0),
            makeMaterial(4, 1),
            makeMaterial(4, 1),
            makeMaterial(4, 1)
        };

        model.textureLookup = { 0, 1, 2 };

        model.textures =
        {
            makeTexture(190374),
            makeTexture(190416),
            makeTexture(191272)
        };

        const std::array units
        {
            makeUnit(0, 0, 0, 0),
            makeUnit(1, 1, 1, 16),
            makeUnit(2, 2, 2, 16),
            makeUnit(3, 3, 0, 16)
        };

        const auto result =
            model.resolveAll(units);

        ASSERT_TRUE(result);
        ASSERT_EQ(result.value().size(), 4u);

        constexpr std::array<std::uint32_t, 4>
            expectedIds
        {
            190374,
            190416,
            191272,
            190374
        };

        constexpr std::array<std::uint32_t, 4>
            expectedTriangles
        {
            90, 66, 4, 15
        };

        for (std::size_t i = 0; i < 4; ++i)
        {
            SCOPED_TRACE(i);

            const auto& resolved =
                result.value()[i];

            const auto& batch = resolved.batch;

            EXPECT_TRUE(resolved.hasResolvedRenderingMetadata());

            EXPECT_EQ(batch.sectionIndex, i);
            EXPECT_EQ(resolved.nativeMaterialIndex(), i);

            EXPECT_EQ(
                model.sections[batch.sectionIndex]
                .triangleCount(),
                expectedTriangles[i]);

            EXPECT_EQ(
                batch.material.state.blendMode,
                i == 0
                ? assets::BlendMode::Opaque
                : assets::BlendMode::Masked);

            EXPECT_EQ(
                batch.material.state.twoSided,
                i != 0);

            ASSERT_EQ(batch.textureBindingCount(), 1u);

            const auto& texture =
                batch.material.textureBindings[0];

            EXPECT_EQ(texture.reference.fileDataId, expectedIds[i]);

            EXPECT_TRUE(assets::PreviewPolicy::effectiveUsage(batch.material, texture).rgb);

            EXPECT_EQ(assets::PreviewPolicy::effectiveUsage(batch.material, texture).alpha, i != 0);
        }

        const auto& first =
            result.value()[0].batch;

        const auto& last =
            result.value()[3].batch;

        EXPECT_EQ(
            first.material.textureBindings[0].reference,
            last.material.textureBindings[0].reference);

        EXPECT_NE(first.material.state, last.material.state);
    }
}
