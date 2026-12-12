#include <gtest/gtest.h>

#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>

#include "wow/rendering/m2/M2TextureResolver.h"
#include "wow/core/Error.h"

namespace wow::rendering::m2
{
    namespace
    {
        formats::m2::M2Texture createTexture(
            std::uint32_t flags = 0,
            std::uint32_t type = 0,
            std::string filename = {})
        {
            formats::m2::M2Texture texture;

            texture.flags = flags;
            texture.type = type;
            texture.filename = std::move(filename);

            return texture;
        }

        struct AddressModeTestCase
        {
            std::uint32_t flags;
            assets::TextureAddressMode expectedU;
            assets::TextureAddressMode expectedV;
        };

        class M2TextureAddressModeTests
            : public testing::TestWithParam<AddressModeTestCase>
        {
        };
    }

    TEST_P(M2TextureAddressModeTests, ResolvesAddressModes)
    {
        const auto& testCase = GetParam();

        const auto resolved =
            M2TextureResolver::resolve(
                createTexture(testCase.flags));

        EXPECT_EQ(
            resolved.sampler.addressU,
            testCase.expectedU);

        EXPECT_EQ(
            resolved.sampler.addressV,
            testCase.expectedV);

        EXPECT_FALSE(resolved.hasUnknownFlags());
    }

    INSTANTIATE_TEST_SUITE_P(
        NativeFlags,
        M2TextureAddressModeTests,
        testing::Values(
            AddressModeTestCase
            {
                0,
                assets::TextureAddressMode::Clamp,
                assets::TextureAddressMode::Clamp
            },
            AddressModeTestCase
            {
                1,
                assets::TextureAddressMode::Repeat,
                assets::TextureAddressMode::Clamp
            },
            AddressModeTestCase
            {
                2,
                assets::TextureAddressMode::Clamp,
                assets::TextureAddressMode::Repeat
            },
            AddressModeTestCase
            {
                3,
                assets::TextureAddressMode::Repeat,
                assets::TextureAddressMode::Repeat
            }));

    TEST(M2TextureResolverTests, KnownFlagMaskIsCorrect)
    {
        EXPECT_EQ(M2KnownTextureFlags, 0x00000003u);
    }

    TEST(M2TextureResolverTests, ResolvesFileDataId)
    {
        const auto resolved =
            M2TextureResolver::resolve(
                createTexture(), 190374);

        ASSERT_TRUE(resolved.reference.fileDataId);

        EXPECT_EQ(
            resolved.reference.fileDataId.value(),
            190374u);

        EXPECT_TRUE(resolved.isFullyResolved());
    }

    TEST(M2TextureResolverTests, ResolvesLegacyFilename)
    {
        const auto resolved =
            M2TextureResolver::resolve(
                createTexture(0, 0, "World\\Texture.blp"));

        EXPECT_EQ(
            resolved.reference.filename,
            "World\\Texture.blp");

        EXPECT_TRUE(resolved.isFullyResolved());
    }

    TEST(M2TextureResolverTests, PreservesBothIdentifiers)
    {
        const auto resolved =
            M2TextureResolver::resolve(
                createTexture(0, 0, "texture.blp"),
                190374);

        EXPECT_TRUE(resolved.reference.hasFileDataId());
        EXPECT_TRUE(resolved.reference.hasFilename());
        EXPECT_TRUE(resolved.isFullyResolved());
    }

    TEST(M2TextureResolverTests, PreservesNativeZeroId)
    {
        const auto resolved =
            M2TextureResolver::resolve(
                createTexture(), 0);

        ASSERT_TRUE(resolved.nativeFileDataId);

        EXPECT_EQ(
            resolved.nativeFileDataId.value(), 0u);

        EXPECT_FALSE(resolved.reference.fileDataId);
        EXPECT_FALSE(resolved.isFullyResolved());
    }

    TEST(M2TextureResolverTests, PreservesAbsentNativeId)
    {
        const auto resolved =
            M2TextureResolver::resolve(createTexture());

        EXPECT_FALSE(resolved.nativeFileDataId);
        EXPECT_FALSE(resolved.reference.fileDataId);
    }

    TEST(M2TextureResolverTests, ZeroIdCanUseFilename)
    {
        const auto resolved =
            M2TextureResolver::resolve(
                createTexture(0, 0, "texture.blp"), 0);

        EXPECT_FALSE(resolved.reference.hasFileDataId());
        EXPECT_TRUE(resolved.reference.hasFilename());
        EXPECT_TRUE(resolved.isFullyResolved());
    }

    TEST(M2TextureResolverTests, MissingIdentityIsUnresolved)
    {
        const auto resolved =
            M2TextureResolver::resolve(createTexture());

        EXPECT_FALSE(resolved.reference.hasIdentity());
        EXPECT_FALSE(resolved.isFullyResolved());
    }

    TEST(M2TextureResolverTests, TypeZeroIsNotReplaceable)
    {
        const auto resolved =
            M2TextureResolver::resolve(createTexture());

        EXPECT_FALSE(resolved.isReplaceable());
    }

    TEST(M2TextureResolverTests, NonzeroTypeIsReplaceable)
    {
        const auto resolved =
            M2TextureResolver::resolve(
                createTexture(0, 1));

        EXPECT_TRUE(resolved.isReplaceable());
        EXPECT_FALSE(resolved.isFullyResolved());
    }

    TEST(M2TextureResolverTests, ReplaceableTextureCanHaveIdentity)
    {
        const auto resolved =
            M2TextureResolver::resolve(
                createTexture(0, 1), 190374);

        EXPECT_TRUE(resolved.reference.hasIdentity());
        EXPECT_TRUE(resolved.isReplaceable());
        EXPECT_FALSE(resolved.isFullyResolved());
    }

    TEST(M2TextureResolverTests, PreservesUnknownFlags)
    {
        const auto resolved =
            M2TextureResolver::resolve(
                createTexture(0x80000004), 190374);

        EXPECT_EQ(
            resolved.unknownFlags,
            0x80000004u);

        EXPECT_TRUE(resolved.hasUnknownFlags());
        EXPECT_FALSE(resolved.isFullyResolved());
    }

    TEST(M2TextureResolverTests, SeparatesKnownAndUnknownFlags)
    {
        const auto resolved =
            M2TextureResolver::resolve(
                createTexture(0x00000005), 190374);

        EXPECT_EQ(
            resolved.sampler.addressU,
            assets::TextureAddressMode::Repeat);

        EXPECT_EQ(
            resolved.sampler.addressV,
            assets::TextureAddressMode::Clamp);

        EXPECT_EQ(resolved.unknownFlags, 4u);
    }

    TEST(M2TextureResolverTests, PreservesAllFlagBits)
    {
        const auto resolved =
            M2TextureResolver::resolve(
                createTexture(0xFFFFFFFF), 190374);

        EXPECT_EQ(
            resolved.nativeTexture.flags,
            0xFFFFFFFFu);

        EXPECT_EQ(
            resolved.unknownFlags,
            0xFFFFFFFCu);
    }

    TEST(M2TextureResolverTests, PreservesNativeDescriptor)
    {
        auto texture =
            createTexture(3, 7, "World\\Texture.blp");

        texture.filenameDescriptor.count = 18;
        texture.filenameDescriptor.offset = 1024;

        const auto resolved =
            M2TextureResolver::resolve(texture, 190374);

        EXPECT_EQ(resolved.nativeTexture, texture);
    }

    TEST(M2TextureResolverTests, IdenticalInputsResolveEqually)
    {
        const auto texture =
            createTexture(3, 0, "texture.blp");

        const auto first =
            M2TextureResolver::resolve(texture, 190374);

        const auto second =
            M2TextureResolver::resolve(texture, 190374);

        EXPECT_EQ(first, second);
    }

    TEST(M2TextureResolverTests, AcceptsEmptyTextureTable)
    {
        const auto result =
            M2TextureResolver::resolveAll({}, {});

        ASSERT_TRUE(result);
        EXPECT_TRUE(result.value().empty());
    }

    TEST(M2TextureResolverTests, AcceptsAbsentTxidTable)
    {
        const std::array textures
        {
            createTexture(0, 0, "first.blp"),
            createTexture(3, 0, "second.blp")
        };

        const auto result =
            M2TextureResolver::resolveAll(textures, {});

        ASSERT_TRUE(result);
        ASSERT_EQ(result.value().size(), 2u);

        EXPECT_TRUE(result.value()[0].isFullyResolved());
        EXPECT_TRUE(result.value()[1].isFullyResolved());

        EXPECT_FALSE(result.value()[0].nativeFileDataId);
        EXPECT_FALSE(result.value()[1].nativeFileDataId);
    }

    TEST(M2TextureResolverTests, ResolvesPositionalTxidEntries)
    {
        const std::array textures
        {
            createTexture(0),
            createTexture(1),
            createTexture(2)
        };

        const std::array<std::uint32_t, 3> ids
        {
            300, 100, 200
        };

        const auto result =
            M2TextureResolver::resolveAll(textures, ids);

        ASSERT_TRUE(result);
        ASSERT_EQ(result.value().size(), 3u);

        EXPECT_EQ(result.value()[0].reference.fileDataId, 300u);
        EXPECT_EQ(result.value()[1].reference.fileDataId, 100u);
        EXPECT_EQ(result.value()[2].reference.fileDataId, 200u);
    }

    TEST(M2TextureResolverTests, PreservesDuplicateIds)
    {
        const std::array textures
        {
            createTexture(0),
            createTexture(3)
        };

        const std::array<std::uint32_t, 2> ids
        {
            190374, 190374
        };

        const auto result =
            M2TextureResolver::resolveAll(textures, ids);

        ASSERT_TRUE(result);
        ASSERT_EQ(result.value().size(), 2u);

        EXPECT_EQ(
            result.value()[0].reference,
            result.value()[1].reference);

        EXPECT_NE(
            result.value()[0].sampler,
            result.value()[1].sampler);
    }

    TEST(M2TextureResolverTests, PreservesZeroIdPositions)
    {
        const std::array textures
        {
            createTexture(),
            createTexture(),
            createTexture()
        };

        const std::array<std::uint32_t, 3> ids
        {
            100, 0, 200
        };

        const auto result =
            M2TextureResolver::resolveAll(textures, ids);

        ASSERT_TRUE(result);
        ASSERT_EQ(result.value().size(), 3u);

        EXPECT_EQ(result.value()[0].reference.fileDataId, 100u);
        EXPECT_FALSE(result.value()[1].reference.fileDataId);
        EXPECT_EQ(result.value()[1].nativeFileDataId, 0u);
        EXPECT_EQ(result.value()[2].reference.fileDataId, 200u);
    }

    TEST(M2TextureResolverTests, RejectsShortTxidTable)
    {
        const std::array textures
        {
            createTexture(),
            createTexture()
        };

        const std::array<std::uint32_t, 1> ids{ 100 };

        const auto result =
            M2TextureResolver::resolveAll(textures, ids);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidData);
    }

    TEST(M2TextureResolverTests, RejectsLongTxidTable)
    {
        const std::array textures
        {
            createTexture()
        };

        const std::array<std::uint32_t, 2> ids
        {
            100, 200
        };

        const auto result =
            M2TextureResolver::resolveAll(textures, ids);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidData);
    }

    TEST(M2TextureResolverTests, RejectsIdsWithoutTextures)
    {
        const std::array<std::uint32_t, 1> ids{ 100 };

        const auto result =
            M2TextureResolver::resolveAll({}, ids);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidData);
    }

    TEST(M2TextureResolverTests, AllowsPartiallyResolvedTable)
    {
        const std::array textures
        {
            createTexture(),
            createTexture(0, 1),
            createTexture(4)
        };

        const std::array<std::uint32_t, 3> ids
        {
            100, 0, 200
        };

        const auto result =
            M2TextureResolver::resolveAll(textures, ids);

        ASSERT_TRUE(result);
        ASSERT_EQ(result.value().size(), 3u);

        EXPECT_TRUE(result.value()[0].isFullyResolved());
        EXPECT_FALSE(result.value()[1].isFullyResolved());
        EXPECT_FALSE(result.value()[2].isFullyResolved());
    }

    TEST(M2TextureResolverTests, ResolvesDesolaceRockTexture)
    {
        const auto resolved =
            M2TextureResolver::resolve(
                createTexture(3), 201609);

        EXPECT_EQ(
            resolved.reference.fileDataId, 201609u);

        EXPECT_EQ(
            resolved.sampler.addressU,
            assets::TextureAddressMode::Repeat);

        EXPECT_EQ(
            resolved.sampler.addressV,
            assets::TextureAddressMode::Repeat);

        EXPECT_TRUE(resolved.isFullyResolved());
    }

    TEST(M2TextureResolverTests, ResolvesCanopyTreeTextures)
    {
        const std::array textures
        {
            createTexture(),
            createTexture(),
            createTexture()
        };

        const std::array<std::uint32_t, 3> ids
        {
            190374, 190416, 191272
        };

        const auto result =
            M2TextureResolver::resolveAll(textures, ids);

        ASSERT_TRUE(result);
        ASSERT_EQ(result.value().size(), 3u);

        for (std::size_t i = 0; i < ids.size(); ++i)
        {
            const auto& texture = result.value()[i];

            EXPECT_EQ(
                texture.reference.fileDataId, ids[i]);

            EXPECT_EQ(
                texture.sampler.addressU,
                assets::TextureAddressMode::Clamp);

            EXPECT_EQ(
                texture.sampler.addressV,
                assets::TextureAddressMode::Clamp);

            EXPECT_TRUE(texture.isFullyResolved());
        }
    }
}