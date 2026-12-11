#include <gtest/gtest.h>

#include <wow/formats/codecs/BcDecoder.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <vector>

namespace wow::formats::codecs
{
    using assets::Image;
    using assets::Rgba8;
    using assets::TextureFormat;

    class BcImageDecoderTests : public ::testing::Test
    {
    protected:

        using Bc1Block =
            std::array<std::byte, Bc1BlockSize>;

        using BcAlphaBlock =
            std::array<std::byte, Bc3BlockSize>;

        static constexpr Rgba8 Red{
            255, 0, 0, 255
        };

        static constexpr Rgba8 Green{
            0, 255, 0, 255
        };

        static constexpr Rgba8 Blue{
            0, 0, 255, 255
        };

        static constexpr Rgba8 White{
            255, 255, 255, 255
        };

        static Bc1Block createBc1Block(
            std::uint16_t endpoint0,
            std::uint16_t endpoint1 = 0,
            std::uint32_t indices = 0
        )
        {
            Bc1Block block{};

            block[0] = static_cast<std::byte>(
                endpoint0 & 0xFFu
                );

            block[1] = static_cast<std::byte>(
                (endpoint0 >> 8) & 0xFFu
                );

            block[2] = static_cast<std::byte>(
                endpoint1 & 0xFFu
                );

            block[3] = static_cast<std::byte>(
                (endpoint1 >> 8) & 0xFFu
                );

            for (std::size_t i = 0; i < 4; ++i)
            {
                block[4 + i] =
                    static_cast<std::byte>(
                        (indices >> (i * 8)) & 0xFFu
                        );
            }

            return block;
        }

        template<std::size_t N>
        static void appendBlock(
            std::vector<std::byte>& data,
            const std::array<std::byte, N>& block
        )
        {
            data.insert(
                data.end(),
                block.begin(),
                block.end()
            );
        }

        static Rgba8 pixelAt(
            const Image& image,
            std::size_t x,
            std::size_t y
        )
        {
            return image.pixels()[
                y * image.width() + x
            ];
        }
    };

    TEST_F(BcImageDecoderTests, DecodesSingleBc1Block)
    {
        const auto block = createBc1Block(0xF800);

        auto result = BcDecoder::decodeImage(
            block,
            4,
            4,
            TextureFormat::BC1
        );

        ASSERT_TRUE(result);

        const auto& image = result.value();

        EXPECT_EQ(image.width(), 4u);
        EXPECT_EQ(image.height(), 4u);
        EXPECT_EQ(image.pixelCount(), 16u);
        EXPECT_EQ(image.dataSize(), 64u);
        EXPECT_EQ(image.format(), TextureFormat::RGBA8);

        for (const auto& pixel : image.pixels())
        {
            EXPECT_EQ(pixel, Red);
        }
    }

    TEST_F(BcImageDecoderTests, DecodesSinglePixelImage)
    {
        const auto block = createBc1Block(0xF800);

        auto result = BcDecoder::decodeImage(
            block,
            1,
            1,
            TextureFormat::BC1
        );

        ASSERT_TRUE(result);

        const auto& image = result.value();

        EXPECT_EQ(image.width(), 1u);
        EXPECT_EQ(image.height(), 1u);
        EXPECT_EQ(image.pixelCount(), 1u);
        EXPECT_EQ(image.dataSize(), 4u);

        EXPECT_EQ(image.pixels()[0], Red);
    }

    TEST_F(BcImageDecoderTests, DecodesSingleBc2Block)
    {
        BcAlphaBlock block{};

        // Explicit alpha = 15 for every pixel.
        for (std::size_t i = 0; i < 8; ++i)
        {
            block[i] = std::byte{ 0xFF };
        }

        // RGB565 endpoint 0 = red.
        block[8] = std::byte{ 0x00 };
        block[9] = std::byte{ 0xF8 };

        auto result = BcDecoder::decodeImage(
            block,
            4,
            4,
            TextureFormat::BC2
        );

        ASSERT_TRUE(result);

        for (const auto& pixel : result.value().pixels())
        {
            EXPECT_EQ(pixel, Red);
        }
    }

    TEST_F(BcImageDecoderTests, DecodesSingleBc3Block)
    {
        BcAlphaBlock block{};

        // Alpha endpoint 0 = 128.
        block[0] = std::byte{ 128 };

        // RGB565 endpoint 0 = red.
        block[8] = std::byte{ 0x00 };
        block[9] = std::byte{ 0xF8 };

        auto result = BcDecoder::decodeImage(
            block,
            4,
            4,
            TextureFormat::BC3
        );

        ASSERT_TRUE(result);

        const Rgba8 expected{ 255, 0, 0, 128 };

        for (const auto& pixel : result.value().pixels())
        {
            EXPECT_EQ(pixel, expected);
        }
    }

    TEST_F(BcImageDecoderTests, DecodesHorizontalBlocks)
    {
        std::vector<std::byte> data;

        appendBlock(data, createBc1Block(0xF800));
        appendBlock(data, createBc1Block(0x001F));

        auto result = BcDecoder::decodeImage(
            data,
            8,
            4,
            TextureFormat::BC1
        );

        ASSERT_TRUE(result);

        const auto& image = result.value();

        for (std::size_t y = 0; y < 4; ++y)
        {
            for (std::size_t x = 0; x < 8; ++x)
            {
                EXPECT_EQ(
                    pixelAt(image, x, y),
                    x < 4 ? Red : Blue
                );
            }
        }
    }

    TEST_F(BcImageDecoderTests, DecodesVerticalBlocks)
    {
        std::vector<std::byte> data;

        appendBlock(data, createBc1Block(0xF800));
        appendBlock(data, createBc1Block(0x001F));

        auto result = BcDecoder::decodeImage(
            data,
            4,
            8,
            TextureFormat::BC1
        );

        ASSERT_TRUE(result);

        const auto& image = result.value();

        for (std::size_t y = 0; y < 8; ++y)
        {
            for (std::size_t x = 0; x < 4; ++x)
            {
                EXPECT_EQ(
                    pixelAt(image, x, y),
                    y < 4 ? Red : Blue
                );
            }
        }
    }

    TEST_F(BcImageDecoderTests, DecodesFourBlockImage)
    {
        std::vector<std::byte> data;

        appendBlock(data, createBc1Block(0xF800));
        appendBlock(data, createBc1Block(0x07E0));
        appendBlock(data, createBc1Block(0x001F));
        appendBlock(data, createBc1Block(0xFFFF));

        auto result = BcDecoder::decodeImage(
            data,
            8,
            8,
            TextureFormat::BC1
        );

        ASSERT_TRUE(result);

        const auto& image = result.value();

        const std::array<Rgba8, 4> expected{
            Red, Green, Blue, White
        };

        for (std::size_t y = 0; y < 8; ++y)
        {
            for (std::size_t x = 0; x < 8; ++x)
            {
                const auto blockIndex =
                    (y / 4) * 2 + (x / 4);

                EXPECT_EQ(
                    pixelAt(image, x, y),
                    expected[blockIndex]
                );
            }
        }
    }

    TEST_F(BcImageDecoderTests, ClipsRightEdge)
    {
        std::vector<std::byte> data;

        appendBlock(data, createBc1Block(0xF800));
        appendBlock(data, createBc1Block(0x001F));

        auto result = BcDecoder::decodeImage(
            data,
            6,
            4,
            TextureFormat::BC1
        );

        ASSERT_TRUE(result);

        const auto& image = result.value();

        EXPECT_EQ(image.pixelCount(), 24u);

        for (std::size_t y = 0; y < 4; ++y)
        {
            for (std::size_t x = 0; x < 6; ++x)
            {
                EXPECT_EQ(
                    pixelAt(image, x, y),
                    x < 4 ? Red : Blue
                );
            }
        }
    }

    TEST_F(BcImageDecoderTests, ClipsBottomEdge)
    {
        std::vector<std::byte> data;

        appendBlock(data, createBc1Block(0xF800));
        appendBlock(data, createBc1Block(0x001F));

        auto result = BcDecoder::decodeImage(
            data,
            4,
            6,
            TextureFormat::BC1
        );

        ASSERT_TRUE(result);

        const auto& image = result.value();

        EXPECT_EQ(image.pixelCount(), 24u);

        for (std::size_t y = 0; y < 6; ++y)
        {
            for (std::size_t x = 0; x < 4; ++x)
            {
                EXPECT_EQ(
                    pixelAt(image, x, y),
                    y < 4 ? Red : Blue
                );
            }
        }
    }

    TEST_F(BcImageDecoderTests, ClipsBothEdges)
    {
        std::vector<std::byte> data;

        appendBlock(data, createBc1Block(0xF800));
        appendBlock(data, createBc1Block(0x07E0));
        appendBlock(data, createBc1Block(0x001F));
        appendBlock(data, createBc1Block(0xFFFF));

        auto result = BcDecoder::decodeImage(
            data,
            6,
            5,
            TextureFormat::BC1
        );

        ASSERT_TRUE(result);

        const auto& image = result.value();

        EXPECT_EQ(image.pixelCount(), 30u);

        const std::array<Rgba8, 4> expected{
            Red, Green, Blue, White
        };

        for (std::size_t y = 0; y < 5; ++y)
        {
            for (std::size_t x = 0; x < 6; ++x)
            {
                const auto blockIndex =
                    (y / 4) * 2 + (x / 4);

                EXPECT_EQ(
                    pixelAt(image, x, y),
                    expected[blockIndex]
                );
            }
        }
    }

    TEST_F(BcImageDecoderTests, PreservesValidBlockPixels)
    {
        const auto block = createBc1Block(
            0xF800,
            0x001F,
            0xE4E4E4E4
        );

        auto result = BcDecoder::decodeImage(
            block,
            3,
            2,
            TextureFormat::BC1
        );

        ASSERT_TRUE(result);

        const auto& image = result.value();

        const Rgba8 interpolated{ 170, 0, 85, 255 };

        const std::array<Rgba8, 6> expected{
            Red, Blue, interpolated,
            Red, Blue, interpolated
        };

        ASSERT_EQ(image.pixelCount(), expected.size());

        for (std::size_t i = 0; i < expected.size(); ++i)
        {
            EXPECT_EQ(image.pixels()[i], expected[i]);
        }
    }

    TEST_F(BcImageDecoderTests, PreservesBc1Transparency)
    {
        const auto block = createBc1Block(
            0x001F,
            0xF800,
            0xFFFFFFFF
        );

        auto result = BcDecoder::decodeImage(
            block,
            4,
            4,
            TextureFormat::BC1,
            Bc1AlphaMode::OneBitAlpha
        );

        ASSERT_TRUE(result);

        const Rgba8 expected{ 0, 0, 0, 0 };

        for (const auto& pixel : result.value().pixels())
        {
            EXPECT_EQ(pixel, expected);
        }
    }

    TEST_F(BcImageDecoderTests, Bc3UsesCorrectBlockStride)
    {
        BcAlphaBlock first{};
        BcAlphaBlock second{};

        // First block: red, alpha 64.
        first[0] = std::byte{ 64 };
        first[8] = std::byte{ 0x00 };
        first[9] = std::byte{ 0xF8 };

        // Second block: blue, alpha 192.
        second[0] = std::byte{ 192 };
        second[8] = std::byte{ 0x1F };
        second[9] = std::byte{ 0x00 };

        std::vector<std::byte> data;

        appendBlock(data, first);
        appendBlock(data, second);

        auto result = BcDecoder::decodeImage(
            data,
            8,
            4,
            TextureFormat::BC3
        );

        ASSERT_TRUE(result);

        const auto& image = result.value();

        const Rgba8 firstColor{ 255, 0, 0, 64 };
        const Rgba8 secondColor{ 0, 0, 255, 192 };

        for (std::size_t y = 0; y < 4; ++y)
        {
            for (std::size_t x = 0; x < 8; ++x)
            {
                EXPECT_EQ(
                    pixelAt(image, x, y),
                    x < 4 ? firstColor : secondColor
                );
            }
        }
    }

    TEST_F(BcImageDecoderTests, RejectsZeroWidth)
    {
        auto result = BcDecoder::decodeImage(
            {},
            0,
            4,
            TextureFormat::BC1
        );

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidArgument
        );
    }

    TEST_F(BcImageDecoderTests, RejectsZeroHeight)
    {
        auto result = BcDecoder::decodeImage(
            {},
            4,
            0,
            TextureFormat::BC1
        );

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidArgument
        );
    }

    TEST_F(BcImageDecoderTests, RejectsUnsupportedFormat)
    {
        const auto block = createBc1Block(0xF800);

        auto result = BcDecoder::decodeImage(
            block,
            4,
            4,
            TextureFormat::RGBA8
        );

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::UnsupportedFormat
        );
    }

    TEST_F(BcImageDecoderTests, RejectsTruncatedPayload)
    {
        const auto block = createBc1Block(0xF800);

        // An 8 x 4 image requires two BC1 blocks.
        auto result = BcDecoder::decodeImage(
            block,
            8,
            4,
            TextureFormat::BC1
        );

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidData
        );
    }

    TEST_F(BcImageDecoderTests, RejectsOversizedPayload)
    {
        const std::array<std::byte, 9> data{};

        auto result = BcDecoder::decodeImage(
            data,
            4,
            4,
            TextureFormat::BC1
        );

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidData
        );
    }

    TEST_F(BcImageDecoderTests, RejectsOverflowingPayloadSize)
    {
        constexpr auto maxDimension =
            std::numeric_limits<std::uint32_t>::max();

        auto result = BcDecoder::decodeImage(
            {},
            maxDimension,
            maxDimension,
            TextureFormat::BC3
        );

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidArgument
        );
    }

    TEST_F(BcImageDecoderTests, RejectsEmptyPayload)
    {
        auto result = BcDecoder::decodeImage(
            {},
            1,
            1,
            TextureFormat::BC3
        );

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidData
        );
    }
}