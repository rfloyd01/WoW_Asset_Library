#include <gtest/gtest.h>

#include "wow/assets/RenderBatch.h"
#include "wow/assets/RenderBatchDraft.h"

namespace wow::assets
{
    TEST(RenderBatchTests, DefaultSectionIndexIsZero)
    {
        const RenderBatchDraft batch;

        EXPECT_EQ(batch.sectionIndex, 0u);
    }

    TEST(RenderBatchTests, DefaultMaterialIsOpaque)
    {
        const RenderBatchDraft batch;

        EXPECT_EQ(
            batch.material.state.blendMode,
            BlendMode::Opaque);
    }

    TEST(RenderBatchTests, DefaultHasNoTextureBindings)
    {
        const RenderBatchDraft batch;

        EXPECT_FALSE(batch.hasTextureBindings());
        EXPECT_EQ(batch.textureBindingCount(), 0u);
    }

    TEST(RenderBatchTests, CountsTextureBindings)
    {
        RenderBatchDraft batch;

        batch.material.textureBindings.resize(3);

        EXPECT_TRUE(batch.hasTextureBindings());
        EXPECT_EQ(batch.textureBindingCount(), 3u);
    }

    TEST(RenderBatchTests, RecognizesValidSection)
    {
        RenderBatchDraft batch;

        batch.sectionIndex = 2;

        EXPECT_TRUE(batch.referencesValidSection(3));
    }

    TEST(RenderBatchTests, RejectsSectionAtEnd)
    {
        RenderBatchDraft batch;

        batch.sectionIndex = 3;

        EXPECT_FALSE(batch.referencesValidSection(3));
    }

    TEST(RenderBatchTests, RejectsEmptySectionCollection)
    {
        const RenderBatchDraft batch;

        EXPECT_FALSE(batch.referencesValidSection(0));
    }

    TEST(RenderBatchTests, EqualityIncludesSectionIndex)
    {
        const RenderBatchDraft first;
        auto second = first;

        second.sectionIndex = 1;

        EXPECT_NE(first, second);
    }

    TEST(RenderBatchTests, EqualityIncludesMaterial)
    {
        const RenderBatchDraft first;
        auto second = first;

        second.material.state.twoSided = true;

        EXPECT_NE(first, second);
    }

    TEST(RenderBatchTests, EqualityIncludesTextureBindings)
    {
        const RenderBatchDraft first;
        auto second = first;

        second.material.textureBindings.emplace_back();

        EXPECT_NE(first, second);
    }

    TEST(MaterialTests, DefaultMaterialHasNoTextureBindings)
    {
        const wow::assets::Material material{};

        EXPECT_EQ(material.textureBindingCount(), 0u);
        EXPECT_FALSE(material.hasTextureBindings());

        EXPECT_EQ(
            material.state.blendMode,
            wow::assets::BlendMode::Opaque);
    }

    TEST(MaterialTests, ReportsOwnedTextureBindings)
    {
        wow::assets::Material material{};

        material.textureBindings.resize(3);

        EXPECT_EQ(material.textureBindingCount(), 3u);
        EXPECT_TRUE(material.hasTextureBindings());
    }

    TEST(MaterialTests, CopyOwnsIndependentTextureBindings)
    {
        wow::assets::Material original{};

        original.textureBindings.resize(1);
        original.textureBindings[0].slot = 2;

        auto copy = original;

        copy.textureBindings[0].slot = 5;

        EXPECT_EQ(original.textureBindings[0].slot, 2u);
        EXPECT_EQ(copy.textureBindings[0].slot, 5u);
    }

    TEST(MaterialTests, StructuralEqualityIncludesMaterialState)
    {
        const wow::assets::Material first{};

        auto second = first;

        EXPECT_EQ(first, second);

        second.state.twoSided = true;

        EXPECT_NE(first, second);
    }

    TEST(MaterialTests, StructuralEqualityIncludesShader)
    {
        const wow::assets::Material first{};

        auto second = first;

        second.shader.edgeFade = true;

        EXPECT_NE(first, second);
    }

    TEST(MaterialTests, StructuralEqualityIncludesTextureBindings)
    {
        const wow::assets::Material first{};

        auto second = first;

        second.textureBindings.emplace_back();

        EXPECT_NE(first, second);
    }
}
namespace wow::assets
{
    TEST(RenderBatchTests, PartialShaderDoesNotAssertSemanticEquivalence)
    {
        Shader a, b;
        a.knowledge = b.knowledge = ShaderKnowledge::RecognizedPartial;
        a.provenance = ShaderProvenance{};
        b.provenance = a.provenance;
        b.provenance->pixelVariant = 3;
        EXPECT_NE(a, b);
        EXPECT_FALSE(a.semanticallyEquivalent(a));
        EXPECT_FALSE(a.semanticallyEquivalent(b));
    }
}

namespace wow::assets
{
    TEST(RenderBatchTests, IndexedBatchValidatesMaterialAndEquality)
    {
        const RenderBatch first{0, 0};
        const RenderBatch second{0, 1};
        EXPECT_FALSE(first.referencesValidMaterial(0));
        EXPECT_TRUE(first.referencesValidMaterial(1));
        EXPECT_FALSE(second.referencesValidMaterial(1));
        EXPECT_NE(first, second);
    }
}
