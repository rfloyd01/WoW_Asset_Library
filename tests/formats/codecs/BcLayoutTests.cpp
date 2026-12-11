#include <gtest/gtest.h>
#include <wow/formats/codecs/BcLayout.h>

namespace wow::formats::codecs
{
    using assets::TextureFormat;
    using core::ErrorCode;

    TEST(BcLayoutTests, MinimumBlock)
    {
        for (auto format : {TextureFormat::BC1, TextureFormat::BC2, TextureFormat::BC3})
        {
            auto result = calculateBcLayout(1, 1, format);
            ASSERT_TRUE(result);
            EXPECT_EQ(result.value().blocksX, 1u);
            EXPECT_EQ(result.value().blocksY, 1u);
            EXPECT_EQ(result.value().blockSize, format == TextureFormat::BC1 ? 8u : 16u);
            EXPECT_EQ(result.value().payloadSize, result.value().blockSize);
        }
    }
    TEST(BcLayoutTests, PartialBlocks)
    {
        auto result = calculateBcLayout(5, 9, TextureFormat::BC3);
        ASSERT_TRUE(result);
        EXPECT_EQ(result.value().blocksX, 2u);
        EXPECT_EQ(result.value().blocksY, 3u);
        EXPECT_EQ(result.value().payloadSize, 96u);
    }
    TEST(BcLayoutTests, ExactBlocks)
    {
        auto result = calculateBcLayout(8, 12, TextureFormat::BC1);
        ASSERT_TRUE(result);
        EXPECT_EQ(result.value().payloadSize, 48u);
    }
    TEST(BcLayoutTests, ZeroDimensions)
    {
        for (auto result : {calculateBcLayout(0, 4, TextureFormat::BC1),
                            calculateBcLayout(4, 0, TextureFormat::BC1)})
        {
            ASSERT_FALSE(result);
            EXPECT_EQ(result.error().code, ErrorCode::InvalidArgument);
        }
    }
    TEST(BcLayoutTests, UnsupportedFormat)
    {
        auto result = calculateBcLayout(4, 4, TextureFormat::BGRA8);
        ASSERT_FALSE(result);
        EXPECT_EQ(result.error().code, ErrorCode::UnsupportedFormat);
    }
    TEST(BcLayoutTests, CallerLimit)
    {
        EXPECT_TRUE(calculateBcLayout(5, 9, TextureFormat::BC3, 96));
        EXPECT_FALSE(calculateBcLayout(5, 9, TextureFormat::BC3, 95));
        EXPECT_FALSE(calculateBcLayout(1, 1, TextureFormat::BC1, 0));
    }
    TEST(BcLayoutTests, NativeSizeLimit)
    {
        constexpr auto max = std::numeric_limits<std::uint32_t>::max();
        EXPECT_FALSE(calculateBcLayout(65536, 65536, TextureFormat::BC3, max));
        EXPECT_FALSE(calculateBcLayout(max, max, TextureFormat::BC3));
    }
}
