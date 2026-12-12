#include <gtest/gtest.h>

#include <limits>

#include "wow/rendering/m2/M2ShaderDependencies.h"

namespace wow::rendering::m2
{
    TEST(M2ShaderDependenciesTests, DefaultIsEmpty)
    {
        const M2ShaderDependencies deps;

        EXPECT_TRUE(deps.empty());
        EXPECT_TRUE(deps.isValid());
        EXPECT_EQ(deps.textureMask(), 0u);
    }

    TEST(M2ShaderDependenciesTests, DetectsRgbDependencies)
    {
        const M2ShaderDependencies deps{ 0x05, 0, 0 };

        EXPECT_TRUE(deps.usesTextureRgb(0));
        EXPECT_FALSE(deps.usesTextureRgb(1));
        EXPECT_TRUE(deps.usesTextureRgb(2));
        EXPECT_FALSE(deps.usesTextureRgb(3));
    }

    TEST(M2ShaderDependenciesTests, DetectsAlphaDependencies)
    {
        const M2ShaderDependencies deps{ 0, 0x0A, 0 };

        EXPECT_FALSE(deps.usesTextureAlpha(0));
        EXPECT_TRUE(deps.usesTextureAlpha(1));
        EXPECT_FALSE(deps.usesTextureAlpha(2));
        EXPECT_TRUE(deps.usesTextureAlpha(3));
    }

    TEST(M2ShaderDependenciesTests, DetectsWeightDependencies)
    {
        const M2ShaderDependencies deps{ 0, 0, 0x06 };

        EXPECT_FALSE(deps.usesTextureWeight(0));
        EXPECT_TRUE(deps.usesTextureWeight(1));
        EXPECT_TRUE(deps.usesTextureWeight(2));
    }

    TEST(M2ShaderDependenciesTests, TextureMaskCombinesChannels)
    {
        const M2ShaderDependencies deps{ 0x03, 0x0C, 0 };

        EXPECT_EQ(deps.textureMask(), 0x0Fu);
    }

    TEST(M2ShaderDependenciesTests, TextureUsageIncludesEitherChannel)
    {
        const M2ShaderDependencies deps{ 0x01, 0x04, 0 };

        EXPECT_TRUE(deps.usesTexture(0));
        EXPECT_FALSE(deps.usesTexture(1));
        EXPECT_TRUE(deps.usesTexture(2));
        EXPECT_FALSE(deps.usesTexture(3));
    }

    TEST(M2ShaderDependenciesTests, WeightDoesNotImplyTextureUsage)
    {
        const M2ShaderDependencies deps{ 0, 0, 0x01 };

        EXPECT_FALSE(deps.empty());
        EXPECT_FALSE(deps.usesTexture(0));
        EXPECT_EQ(deps.textureMask(), 0u);
    }

    TEST(M2ShaderDependenciesTests, RejectsOutOfRangeTextureSlots)
    {
        const M2ShaderDependencies deps{ 0x0F, 0x0F, 0 };

        EXPECT_FALSE(deps.usesTextureRgb(4));
        EXPECT_FALSE(deps.usesTextureAlpha(4));
        EXPECT_FALSE(deps.usesTexture(4));
    }

    TEST(M2ShaderDependenciesTests, RejectsOutOfRangeWeightSlots)
    {
        const M2ShaderDependencies deps{ 0, 0, 0x07 };

        EXPECT_FALSE(deps.usesTextureWeight(3));
    }

    TEST(M2ShaderDependenciesTests, HandlesMaximumSlotIndex)
    {
        const M2ShaderDependencies deps{ 0x0F, 0x0F, 0x07 };

        constexpr auto slot =
            std::numeric_limits<std::size_t>::max();

        EXPECT_FALSE(deps.usesTexture(slot));
        EXPECT_FALSE(deps.usesTextureWeight(slot));
    }

    TEST(M2ShaderDependenciesTests, AllSupportedBitsAreValid)
    {
        const M2ShaderDependencies deps{ 0x0F, 0x0F, 0x07 };

        EXPECT_TRUE(deps.isValid());
    }

    TEST(M2ShaderDependenciesTests, InvalidRgbMask)
    {
        const M2ShaderDependencies deps{ 0x10, 0, 0 };

        EXPECT_FALSE(deps.isValid());
    }

    TEST(M2ShaderDependenciesTests, InvalidAlphaMask)
    {
        const M2ShaderDependencies deps{ 0, 0x10, 0 };

        EXPECT_FALSE(deps.isValid());
    }

    TEST(M2ShaderDependenciesTests, InvalidWeightMask)
    {
        const M2ShaderDependencies deps{ 0, 0, 0x08 };

        EXPECT_FALSE(deps.isValid());
    }

    TEST(M2ShaderDependenciesTests, CombinesDependencies)
    {
        const M2ShaderDependencies first{ 0x01, 0x02, 0x01 };
        const M2ShaderDependencies second{ 0x04, 0x08, 0x06 };

        const M2ShaderDependencies expected{ 0x05, 0x0A, 0x07 };

        EXPECT_EQ(first.combinedWith(second), expected);
    }

    TEST(M2ShaderDependenciesTests, CombinationIsCommutative)
    {
        const M2ShaderDependencies first{ 0x01, 0x02, 0x01 };
        const M2ShaderDependencies second{ 0x04, 0x08, 0x06 };

        EXPECT_EQ(
            first.combinedWith(second),
            second.combinedWith(first));
    }

    TEST(M2ShaderDependenciesTests, CombinationWithEmptyIsIdentity)
    {
        const M2ShaderDependencies deps{ 0x03, 0x04, 0x02 };

        EXPECT_EQ(deps.combinedWith({}), deps);
    }

    TEST(M2ShaderDependenciesTests, SupportsCompileTimeEvaluation)
    {
        constexpr M2ShaderDependencies deps{ 0x01, 0x02, 0x04 };

        static_assert(deps.isValid());
        static_assert(deps.usesTextureRgb(0));
        static_assert(deps.usesTextureAlpha(1));
        static_assert(deps.usesTextureWeight(2));
        static_assert(deps.textureMask() == 0x03);

        SUCCEED();
    }
}