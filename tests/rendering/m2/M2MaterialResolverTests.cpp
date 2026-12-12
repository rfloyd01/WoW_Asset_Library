#include <gtest/gtest.h>

#include <cstdint>
#include <limits>

#include "wow/rendering/m2/M2MaterialResolver.h"

namespace wow::rendering::m2
{
    namespace
    {
        struct BlendModeTestCase
        {
            std::uint16_t nativeMode;
            assets::BlendMode expectedMode;
        };

        class M2BlendModeTests
            : public testing::TestWithParam<BlendModeTestCase>
        {
        };
    }

    TEST_P(M2BlendModeTests, ResolvesNativeBlendMode)
    {
        const auto& testCase = GetParam();

        const formats::m2::M2Material material
        {
            .flags = 0,
            .blendingMode = testCase.nativeMode
        };

        const auto resolved =
            M2MaterialResolver::resolve(material);

        EXPECT_EQ(
            resolved.state.blendMode,
            testCase.expectedMode);

        EXPECT_EQ(
            resolved.nativeMaterial.blendingMode,
            testCase.nativeMode);
    }

    INSTANTIATE_TEST_SUITE_P(
        NativeModes,
        M2BlendModeTests,
        testing::Values(
            BlendModeTestCase{ 0, assets::BlendMode::Opaque },
            BlendModeTestCase{ 1, assets::BlendMode::Masked },
            BlendModeTestCase{ 2, assets::BlendMode::AlphaBlend },
            BlendModeTestCase{ 3, assets::BlendMode::Additive },
            BlendModeTestCase{ 4, assets::BlendMode::AlphaAdditive },
            BlendModeTestCase{ 5, assets::BlendMode::Modulate },
            BlendModeTestCase{ 6, assets::BlendMode::Modulate2x },
            BlendModeTestCase{ 7, assets::BlendMode::BlendAdd },
            BlendModeTestCase{ 8, assets::BlendMode::Unknown },
            BlendModeTestCase{ 65535, assets::BlendMode::Unknown }
        ));

    TEST(M2MaterialResolverTests, KnownFlagMaskIsCorrect)
    {
        EXPECT_EQ(M2KnownMaterialFlags, 0x001Du);
    }

    TEST(M2MaterialResolverTests, ResolvesDefaultMaterial)
    {
        const formats::m2::M2Material material;

        const auto resolved =
            M2MaterialResolver::resolve(material);

        EXPECT_EQ(resolved.state.blendMode,
            assets::BlendMode::Opaque);

        EXPECT_FALSE(resolved.state.unlit);
        EXPECT_FALSE(resolved.state.twoSided);
        EXPECT_TRUE(resolved.state.depthTest);
        EXPECT_TRUE(resolved.state.depthWrite);

        EXPECT_TRUE(resolved.isFullyResolved());
    }

    TEST(M2MaterialResolverTests, ResolvesUnlitFlag)
    {
        const auto resolved =
            M2MaterialResolver::resolve({ 0x0001, 0 });

        EXPECT_TRUE(resolved.state.unlit);
        EXPECT_FALSE(resolved.state.twoSided);
        EXPECT_TRUE(resolved.state.depthTest);
        EXPECT_TRUE(resolved.state.depthWrite);
    }

    TEST(M2MaterialResolverTests, ResolvesTwoSidedFlag)
    {
        const auto resolved =
            M2MaterialResolver::resolve({ 0x0004, 0 });

        EXPECT_FALSE(resolved.state.unlit);
        EXPECT_TRUE(resolved.state.twoSided);
        EXPECT_TRUE(resolved.state.depthTest);
        EXPECT_TRUE(resolved.state.depthWrite);
    }

    TEST(M2MaterialResolverTests, ResolvesDisableDepthTestFlag)
    {
        const auto resolved =
            M2MaterialResolver::resolve({ 0x0008, 0 });

        EXPECT_FALSE(resolved.state.depthTest);
        EXPECT_TRUE(resolved.state.depthWrite);
    }

    TEST(M2MaterialResolverTests, ResolvesDisableDepthWriteFlag)
    {
        const auto resolved =
            M2MaterialResolver::resolve({ 0x0010, 0 });

        EXPECT_TRUE(resolved.state.depthTest);
        EXPECT_FALSE(resolved.state.depthWrite);
    }

    TEST(M2MaterialResolverTests, ResolvesCombinedFlags)
    {
        const auto resolved =
            M2MaterialResolver::resolve({ 0x0005, 0 });

        EXPECT_TRUE(resolved.state.unlit);
        EXPECT_TRUE(resolved.state.twoSided);
        EXPECT_TRUE(resolved.state.depthTest);
        EXPECT_TRUE(resolved.state.depthWrite);
    }

    TEST(M2MaterialResolverTests, ResolvesAllKnownFlags)
    {
        const auto resolved =
            M2MaterialResolver::resolve({ 0x001D, 0 });

        EXPECT_TRUE(resolved.state.unlit);
        EXPECT_TRUE(resolved.state.twoSided);
        EXPECT_FALSE(resolved.state.depthTest);
        EXPECT_FALSE(resolved.state.depthWrite);

        EXPECT_FALSE(resolved.hasUnknownFlags());
        EXPECT_TRUE(resolved.isFullyResolved());
    }

    TEST(M2MaterialResolverTests, PreservesUninterpretedFlag)
    {
        const auto resolved =
            M2MaterialResolver::resolve({ 0x0002, 0 });

        EXPECT_EQ(resolved.unknownFlags, 0x0002u);
        EXPECT_TRUE(resolved.hasUnknownFlags());
        EXPECT_FALSE(resolved.isFullyResolved());
    }

    TEST(M2MaterialResolverTests, SeparatesKnownAndUnknownFlags)
    {
        const auto resolved =
            M2MaterialResolver::resolve({ 0x0025, 0 });

        EXPECT_TRUE(resolved.state.unlit);
        EXPECT_TRUE(resolved.state.twoSided);

        EXPECT_EQ(resolved.unknownFlags, 0x0020u);
        EXPECT_FALSE(resolved.isFullyResolved());
    }

    TEST(M2MaterialResolverTests, PreservesAllFlagBits)
    {
        const auto resolved =
            M2MaterialResolver::resolve({ 0xFFFF, 0 });

        EXPECT_EQ(resolved.nativeMaterial.flags, 0xFFFFu);
        EXPECT_EQ(resolved.unknownFlags, 0xFFE2u);

        EXPECT_TRUE(resolved.state.unlit);
        EXPECT_TRUE(resolved.state.twoSided);
        EXPECT_FALSE(resolved.state.depthTest);
        EXPECT_FALSE(resolved.state.depthWrite);
    }

    TEST(M2MaterialResolverTests, PreservesOriginalMaterial)
    {
        const formats::m2::M2Material material
        {
            .flags = 0xA005,
            .blendingMode = 123
        };

        const auto resolved =
            M2MaterialResolver::resolve(material);

        EXPECT_EQ(resolved.nativeMaterial, material);
    }

    TEST(M2MaterialResolverTests, UnknownBlendModeIsNotFullyResolved)
    {
        const auto resolved =
            M2MaterialResolver::resolve({ 0, 123 });

        EXPECT_EQ(resolved.state.blendMode,
            assets::BlendMode::Unknown);

        EXPECT_FALSE(resolved.hasUnknownFlags());
        EXPECT_FALSE(resolved.isFullyResolved());
    }

    TEST(M2MaterialResolverTests, UnknownFlagsAreNotFullyResolved)
    {
        const auto resolved =
            M2MaterialResolver::resolve({ 0x8000, 0 });

        EXPECT_TRUE(resolved.state.hasKnownBlendMode());
        EXPECT_TRUE(resolved.hasUnknownFlags());
        EXPECT_FALSE(resolved.isFullyResolved());
    }

    TEST(M2MaterialResolverTests, AlphaBlendCanEnableDepthWrite)
    {
        const auto resolved =
            M2MaterialResolver::resolve({ 0, 2 });

        EXPECT_EQ(resolved.state.blendMode,
            assets::BlendMode::AlphaBlend);

        EXPECT_TRUE(resolved.state.depthWrite);
    }

    TEST(M2MaterialResolverTests, AlphaBlendCanDisableDepthWrite)
    {
        const auto resolved =
            M2MaterialResolver::resolve({ 0x0010, 2 });

        EXPECT_EQ(resolved.state.blendMode,
            assets::BlendMode::AlphaBlend);

        EXPECT_FALSE(resolved.state.depthWrite);
    }

    TEST(M2MaterialResolverTests, OpaqueCanDisableDepthWrite)
    {
        const auto resolved =
            M2MaterialResolver::resolve({ 0x0010, 0 });

        EXPECT_EQ(resolved.state.blendMode,
            assets::BlendMode::Opaque);

        EXPECT_FALSE(resolved.state.depthWrite);
    }

    TEST(M2MaterialResolverTests, ResolvesDesolaceRockMaterial)
    {
        const auto resolved =
            M2MaterialResolver::resolve({ 0, 0 });

        EXPECT_EQ(resolved.state.blendMode,
            assets::BlendMode::Opaque);

        EXPECT_FALSE(resolved.state.twoSided);
        EXPECT_FALSE(resolved.state.unlit);
        EXPECT_TRUE(resolved.state.depthTest);
        EXPECT_TRUE(resolved.state.depthWrite);
        EXPECT_TRUE(resolved.isFullyResolved());
    }

    TEST(M2MaterialResolverTests, ResolvesCanopyTreeMaterial)
    {
        const auto resolved =
            M2MaterialResolver::resolve({ 0x0004, 1 });

        EXPECT_EQ(resolved.state.blendMode,
            assets::BlendMode::Masked);

        EXPECT_TRUE(resolved.state.twoSided);
        EXPECT_FALSE(resolved.state.unlit);
        EXPECT_TRUE(resolved.state.depthTest);
        EXPECT_TRUE(resolved.state.depthWrite);
        EXPECT_TRUE(resolved.isFullyResolved());
    }

    TEST(M2MaterialResolverTests, DistinguishesTreeMaterialStates)
    {
        const auto trunk =
            M2MaterialResolver::resolve({ 0, 0 });

        const auto canopy =
            M2MaterialResolver::resolve({ 0x0004, 1 });

        EXPECT_NE(trunk.state, canopy.state);
    }

    TEST(M2MaterialResolverTests, IdenticalMaterialsResolveEqually)
    {
        const auto first =
            M2MaterialResolver::resolve({ 0x0004, 1 });

        const auto second =
            M2MaterialResolver::resolve({ 0x0004, 1 });

        EXPECT_EQ(first, second);
    }

    TEST(M2MaterialResolverTests, ExhaustivelyPreservesFlagBits)
    {
        constexpr auto maxFlags =
            std::numeric_limits<std::uint16_t>::max();

        for (std::uint32_t flags = 0;
            flags <= maxFlags;
            ++flags)
        {
            const auto nativeFlags =
                static_cast<std::uint16_t>(flags);

            const auto resolved =
                M2MaterialResolver::resolve(
                    { nativeFlags, 0 });

            const auto knownFlags =
                static_cast<std::uint16_t>(
                    nativeFlags & M2KnownMaterialFlags);

            ASSERT_EQ(
                resolved.nativeMaterial.flags,
                nativeFlags);

            ASSERT_EQ(
                knownFlags | resolved.unknownFlags,
                nativeFlags);

            ASSERT_EQ(
                knownFlags & resolved.unknownFlags,
                0u);

            ASSERT_EQ(resolved.state.unlit,
                (flags & 0x0001) != 0);

            ASSERT_EQ(resolved.state.twoSided,
                (flags & 0x0004) != 0);

            ASSERT_EQ(resolved.state.depthTest,
                (flags & 0x0008) == 0);

            ASSERT_EQ(resolved.state.depthWrite,
                (flags & 0x0010) == 0);
        }
    }
}