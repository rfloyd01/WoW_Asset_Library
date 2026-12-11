#include <gtest/gtest.h>

#include "wow/assets/RenderBatch.h"

namespace wow::assets
{
    TEST(RenderBatchTests, DefaultSectionIndexIsZero)
    {
        const RenderBatch batch;

        EXPECT_EQ(batch.sectionIndex, 0u);
    }

    TEST(RenderBatchTests, DefaultMaterialIsOpaque)
    {
        const RenderBatch batch;

        EXPECT_EQ(
            batch.material.blendMode,
            BlendMode::Opaque);
    }

    TEST(RenderBatchTests, DefaultHasNoTextureBindings)
    {
        const RenderBatch batch;

        EXPECT_FALSE(batch.hasTextureBindings());
        EXPECT_EQ(batch.textureBindingCount(), 0u);
    }

    TEST(RenderBatchTests, CountsTextureBindings)
    {
        RenderBatch batch;

        batch.textureBindings.resize(3);

        EXPECT_TRUE(batch.hasTextureBindings());
        EXPECT_EQ(batch.textureBindingCount(), 3u);
    }

    TEST(RenderBatchTests, RecognizesValidSection)
    {
        RenderBatch batch;

        batch.sectionIndex = 2;

        EXPECT_TRUE(batch.referencesValidSection(3));
    }

    TEST(RenderBatchTests, RejectsSectionAtEnd)
    {
        RenderBatch batch;

        batch.sectionIndex = 3;

        EXPECT_FALSE(batch.referencesValidSection(3));
    }

    TEST(RenderBatchTests, RejectsEmptySectionCollection)
    {
        const RenderBatch batch;

        EXPECT_FALSE(batch.referencesValidSection(0));
    }

    TEST(RenderBatchTests, EqualityIncludesSectionIndex)
    {
        const RenderBatch first;
        auto second = first;

        second.sectionIndex = 1;

        EXPECT_NE(first, second);
    }

    TEST(RenderBatchTests, EqualityIncludesMaterial)
    {
        const RenderBatch first;
        auto second = first;

        second.material.twoSided = true;

        EXPECT_NE(first, second);
    }

    TEST(RenderBatchTests, EqualityIncludesTextureBindings)
    {
        const RenderBatch first;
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
