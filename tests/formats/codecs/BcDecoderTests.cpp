#include <gtest/gtest.h>

#include <wow/formats/codecs/BcDecoder.h>

#include <array>
#include <cstddef>
#include <cstdint>

namespace wow::formats::codecs
{
    using assets::Rgba8;

    TEST(BcDecoderTests, DecodesRgb565Black)
    {
        const Rgba8 expected{ 0, 0, 0, 255 };

        EXPECT_EQ(
            BcDecoder::decodeRgb565(0x0000),
            expected
        );
    }

    TEST(BcDecoderTests, DecodesRgb565White)
    {
        const Rgba8 expected{ 255, 255, 255, 255 };

        EXPECT_EQ(
            BcDecoder::decodeRgb565(0xFFFF),
            expected
        );
    }

    TEST(BcDecoderTests, DecodesRgb565Red)
    {
        const Rgba8 expected{ 255, 0, 0, 255 };

        EXPECT_EQ(
            BcDecoder::decodeRgb565(0xF800),
            expected
        );
    }

    TEST(BcDecoderTests, DecodesRgb565Green)
    {
        const Rgba8 expected{ 0, 255, 0, 255 };

        EXPECT_EQ(
            BcDecoder::decodeRgb565(0x07E0),
            expected
        );
    }

    TEST(BcDecoderTests, DecodesRgb565Blue)
    {
        const Rgba8 expected{ 0, 0, 255, 255 };

        EXPECT_EQ(
            BcDecoder::decodeRgb565(0x001F),
            expected
        );
    }

    TEST(BcDecoderTests, DecodesRgb565IntermediateColor)
    {
        // RGB565 channels:
        // Red   = 16
        // Green = 32
        // Blue  = 8

        const Rgba8 expected{ 132, 130, 66, 255 };

        EXPECT_EQ(
            BcDecoder::decodeRgb565(0x8408),
            expected
        );
    }

    TEST(BcDecoderTests, DecodesRgb565LowestNonzeroChannels)
    {
        const Rgba8 expected{ 8, 4, 8, 255 };

        EXPECT_EQ(
            BcDecoder::decodeRgb565(0x0821),
            expected
        );
    }

    class Bc1DecoderTests : public ::testing::Test
    {
    protected:

        using CompressedBlock =
            std::array<std::byte, Bc1BlockSize>;

        static CompressedBlock createBlock(
            std::uint16_t endpoint0,
            std::uint16_t endpoint1,
            std::uint32_t indices
        )
        {
            CompressedBlock block{};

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
                block[4 + i] = static_cast<std::byte>(
                    (indices >> (i * 8)) & 0xFFu
                    );
            }

            return block;
        }
    };

    TEST_F(Bc1DecoderTests, DecodesSolidEndpointZero)
    {
        const auto block = createBlock(
            0xF800,
            0x001F,
            0x00000000
        );

        auto result = BcDecoder::decodeBc1Block(
            block,
            Bc1AlphaMode::Opaque
        );

        ASSERT_TRUE(result);

        const Rgba8 expected{ 255, 0, 0, 255 };

        for (const auto& pixel : result.value())
        {
            EXPECT_EQ(pixel, expected);
        }
    }

    TEST_F(Bc1DecoderTests, DecodesSolidEndpointOne)
    {
        const auto block = createBlock(
            0xF800,
            0x001F,
            0x55555555
        );

        auto result = BcDecoder::decodeBc1Block(
            block,
            Bc1AlphaMode::Opaque
        );

        ASSERT_TRUE(result);

        const Rgba8 expected{ 0, 0, 255, 255 };

        for (const auto& pixel : result.value())
        {
            EXPECT_EQ(pixel, expected);
        }
    }

    TEST_F(Bc1DecoderTests, DecodesFourColorPalette)
    {
        const auto block = createBlock(
            0xF800,
            0x001F,
            0xE4E4E4E4
        );

        auto result = BcDecoder::decodeBc1Block(
            block,
            Bc1AlphaMode::Opaque
        );

        ASSERT_TRUE(result);

        const std::array<Rgba8, 4> expected{
            Rgba8{255, 0, 0, 255},
            Rgba8{0, 0, 255, 255},
            Rgba8{170, 0, 85, 255},
            Rgba8{85, 0, 170, 255}
        };

        const auto& pixels = result.value();

        for (std::size_t i = 0; i < pixels.size(); ++i)
        {
            SCOPED_TRACE(i);

            EXPECT_EQ(pixels[i], expected[i % 4]);
        }
    }

    TEST_F(Bc1DecoderTests, DecodesOpaqueThreeColorPalette)
    {
        const auto block = createBlock(
            0x001F,
            0xF800,
            0xE4E4E4E4
        );

        auto result = BcDecoder::decodeBc1Block(
            block,
            Bc1AlphaMode::Opaque
        );

        ASSERT_TRUE(result);

        const std::array<Rgba8, 4> expected{
            Rgba8{0, 0, 255, 255},
            Rgba8{255, 0, 0, 255},
            Rgba8{127, 0, 127, 255},
            Rgba8{0, 0, 0, 255}
        };

        const auto& pixels = result.value();

        for (std::size_t i = 0; i < pixels.size(); ++i)
        {
            SCOPED_TRACE(i);

            EXPECT_EQ(pixels[i], expected[i % 4]);
        }
    }

    TEST_F(Bc1DecoderTests, DecodesOneBitAlphaPalette)
    {
        const auto block = createBlock(
            0x001F,
            0xF800,
            0xE4E4E4E4
        );

        auto result = BcDecoder::decodeBc1Block(
            block,
            Bc1AlphaMode::OneBitAlpha
        );

        ASSERT_TRUE(result);

        const std::array<Rgba8, 4> expected{
            Rgba8{0, 0, 255, 255},
            Rgba8{255, 0, 0, 255},
            Rgba8{127, 0, 127, 255},
            Rgba8{0, 0, 0, 0}
        };

        const auto& pixels = result.value();

        for (std::size_t i = 0; i < pixels.size(); ++i)
        {
            SCOPED_TRACE(i);

            EXPECT_EQ(pixels[i], expected[i % 4]);
        }
    }

    TEST_F(Bc1DecoderTests, FourColorModeRemainsOpaque)
    {
        const auto block = createBlock(
            0xF800,
            0x001F,
            0xFFFFFFFF
        );

        auto result = BcDecoder::decodeBc1Block(
            block,
            Bc1AlphaMode::OneBitAlpha
        );

        ASSERT_TRUE(result);

        const Rgba8 expected{ 85, 0, 170, 255 };

        for (const auto& pixel : result.value())
        {
            EXPECT_EQ(pixel, expected);
        }
    }

    TEST_F(Bc1DecoderTests, EqualEndpointsUseThreeColorMode)
    {
        const auto block = createBlock(
            0xF800,
            0xF800,
            0xE4E4E4E4
        );

        auto result = BcDecoder::decodeBc1Block(
            block,
            Bc1AlphaMode::OneBitAlpha
        );

        ASSERT_TRUE(result);

        const Rgba8 red{ 255, 0, 0, 255 };
        const Rgba8 transparent{ 0, 0, 0, 0 };

        const auto& pixels = result.value();

        for (std::size_t i = 0; i < pixels.size(); ++i)
        {
            SCOPED_TRACE(i);

            EXPECT_EQ(
                pixels[i],
                i % 4 == 3 ? transparent : red
            );
        }
    }

    TEST_F(Bc1DecoderTests, PreservesRowMajorPixelOrdering)
    {
        const auto block = createBlock(
            0xF800,
            0x001F,
            0xFFAA5500
        );

        auto result = BcDecoder::decodeBc1Block(
            block,
            Bc1AlphaMode::Opaque
        );

        ASSERT_TRUE(result);

        const std::array<Rgba8, 4> expected{
            Rgba8{255, 0, 0, 255},
            Rgba8{0, 0, 255, 255},
            Rgba8{170, 0, 85, 255},
            Rgba8{85, 0, 170, 255}
        };

        const auto& pixels = result.value();

        for (std::size_t i = 0; i < pixels.size(); ++i)
        {
            SCOPED_TRACE(i);

            EXPECT_EQ(pixels[i], expected[i / 4]);
        }
    }

    TEST_F(Bc1DecoderTests, DecodesFirstPixelIndex)
    {
        const auto block = createBlock(
            0xF800,
            0x001F,
            0x00000001
        );

        auto result = BcDecoder::decodeBc1Block(
            block,
            Bc1AlphaMode::Opaque
        );

        ASSERT_TRUE(result);

        const Rgba8 red{ 255, 0, 0, 255 };
        const Rgba8 blue{ 0, 0, 255, 255 };

        const auto& pixels = result.value();

        EXPECT_EQ(pixels[0], blue);

        for (std::size_t i = 1; i < pixels.size(); ++i)
        {
            EXPECT_EQ(pixels[i], red);
        }
    }

    TEST_F(Bc1DecoderTests, DecodesLastPixelIndex)
    {
        const auto block = createBlock(
            0xF800,
            0x001F,
            0x40000000
        );

        auto result = BcDecoder::decodeBc1Block(
            block,
            Bc1AlphaMode::Opaque
        );

        ASSERT_TRUE(result);

        const Rgba8 red{ 255, 0, 0, 255 };
        const Rgba8 blue{ 0, 0, 255, 255 };

        const auto& pixels = result.value();

        for (std::size_t i = 0; i < 15; ++i)
        {
            EXPECT_EQ(pixels[i], red);
        }

        EXPECT_EQ(pixels[15], blue);
    }

    TEST_F(Bc1DecoderTests, RejectsEmptyBlock)
    {
        auto result = BcDecoder::decodeBc1Block(
            std::span<const std::byte>{},
            Bc1AlphaMode::Opaque
        );

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidArgument
        );
    }

    TEST_F(Bc1DecoderTests, RejectsEveryTruncatedBlock)
    {
        const auto block = createBlock(
            0xF800,
            0x001F,
            0xE4E4E4E4
        );

        const std::span<const std::byte> bytes{ block };

        for (std::size_t size = 0;
            size < bytes.size();
            ++size)
        {
            SCOPED_TRACE(size);

            auto result = BcDecoder::decodeBc1Block(
                bytes.first(size),
                Bc1AlphaMode::Opaque
            );

            ASSERT_FALSE(result);

            EXPECT_EQ(
                result.error().code,
                core::ErrorCode::InvalidArgument
            );
        }
    }

    TEST_F(Bc1DecoderTests, RejectsOversizedBlock)
    {
        const std::array<std::byte, 9> block{};

        auto result = BcDecoder::decodeBc1Block(
            block,
            Bc1AlphaMode::Opaque
        );

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidArgument
        );
    }

    class BcAlphaDecoderTests : public ::testing::Test
    {
    protected:

        using CompressedBlock =
            std::array<std::byte, 16>;

        static void writeColorBlock(
            CompressedBlock& block,
            std::uint16_t endpoint0,
            std::uint16_t endpoint1,
            std::uint32_t indices
        )
        {
            block[8] = static_cast<std::byte>(
                endpoint0 & 0xFFu
                );

            block[9] = static_cast<std::byte>(
                (endpoint0 >> 8) & 0xFFu
                );

            block[10] = static_cast<std::byte>(
                endpoint1 & 0xFFu
                );

            block[11] = static_cast<std::byte>(
                (endpoint1 >> 8) & 0xFFu
                );

            for (std::size_t i = 0; i < 4; ++i)
            {
                block[12 + i] =
                    static_cast<std::byte>(
                        (indices >> (i * 8)) & 0xFFu
                        );
            }
        }

        static CompressedBlock createBc2Block(
            std::uint64_t alphaBits,
            std::uint16_t endpoint0 = 0xF800,
            std::uint16_t endpoint1 = 0x001F,
            std::uint32_t colorIndices = 0
        )
        {
            CompressedBlock block{};

            for (std::size_t i = 0; i < 8; ++i)
            {
                block[i] = static_cast<std::byte>(
                    (alphaBits >> (i * 8)) & 0xFFu
                    );
            }

            writeColorBlock(
                block,
                endpoint0,
                endpoint1,
                colorIndices
            );

            return block;
        }

        static CompressedBlock createBc3Block(
            std::uint8_t alpha0,
            std::uint8_t alpha1,
            std::uint64_t alphaIndices,
            std::uint16_t endpoint0 = 0xF800,
            std::uint16_t endpoint1 = 0x001F,
            std::uint32_t colorIndices = 0
        )
        {
            CompressedBlock block{};

            block[0] = static_cast<std::byte>(alpha0);
            block[1] = static_cast<std::byte>(alpha1);

            for (std::size_t i = 0; i < 6; ++i)
            {
                block[2 + i] =
                    static_cast<std::byte>(
                        (alphaIndices >> (i * 8)) & 0xFFu
                        );
            }

            writeColorBlock(
                block,
                endpoint0,
                endpoint1,
                colorIndices
            );

            return block;
        }
    };

    TEST_F(BcAlphaDecoderTests, Bc2DecodesTransparentBlock)
    {
        const auto block = createBc2Block(0);

        auto result = BcDecoder::decodeBc2Block(block);

        ASSERT_TRUE(result);

        const Rgba8 expected{ 255, 0, 0, 0 };

        for (const auto& pixel : result.value())
        {
            EXPECT_EQ(pixel, expected);
        }
    }

    TEST_F(BcAlphaDecoderTests, Bc2DecodesOpaqueBlock)
    {
        const auto block =
            createBc2Block(0xFFFFFFFFFFFFFFFFull);

        auto result = BcDecoder::decodeBc2Block(block);

        ASSERT_TRUE(result);

        const Rgba8 expected{ 255, 0, 0, 255 };

        for (const auto& pixel : result.value())
        {
            EXPECT_EQ(pixel, expected);
        }
    }

    TEST_F(BcAlphaDecoderTests, Bc2DecodesAllAlphaLevels)
    {
        const auto block =
            createBc2Block(0xFEDCBA9876543210ull);

        auto result = BcDecoder::decodeBc2Block(block);

        ASSERT_TRUE(result);

        for (std::size_t i = 0; i < 16; ++i)
        {
            SCOPED_TRACE(i);

            const Rgba8 expected{
                255,
                0,
                0,
                static_cast<std::uint8_t>(i * 17)
            };

            EXPECT_EQ(result.value()[i], expected);
        }
    }

    TEST_F(BcAlphaDecoderTests, Bc2DecodesFirstPixelAlpha)
    {
        const auto block = createBc2Block(0xFull);

        auto result = BcDecoder::decodeBc2Block(block);

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value()[0].a, 255u);

        for (std::size_t i = 1; i < 16; ++i)
        {
            EXPECT_EQ(result.value()[i].a, 0u);
        }
    }

    TEST_F(BcAlphaDecoderTests, Bc2DecodesLastPixelAlpha)
    {
        const auto block =
            createBc2Block(0xF000000000000000ull);

        auto result = BcDecoder::decodeBc2Block(block);

        ASSERT_TRUE(result);

        for (std::size_t i = 0; i < 15; ++i)
        {
            EXPECT_EQ(result.value()[i].a, 0u);
        }

        EXPECT_EQ(result.value()[15].a, 255u);
    }

    TEST_F(BcAlphaDecoderTests, Bc2ForcesFourColorMode)
    {
        const auto block = createBc2Block(
            0xFFFFFFFFFFFFFFFFull,
            0x001F,
            0xF800,
            0xE4E4E4E4
        );

        auto result = BcDecoder::decodeBc2Block(block);

        ASSERT_TRUE(result);

        const std::array<Rgba8, 4> expected{
            Rgba8{0, 0, 255, 255},
            Rgba8{255, 0, 0, 255},
            Rgba8{85, 0, 170, 255},
            Rgba8{170, 0, 85, 255}
        };

        for (std::size_t i = 0; i < 16; ++i)
        {
            SCOPED_TRACE(i);

            EXPECT_EQ(
                result.value()[i],
                expected[i % 4]
            );
        }
    }

    TEST_F(BcAlphaDecoderTests, Bc2RejectsTruncatedBlocks)
    {
        const auto block = createBc2Block(0);

        const std::span<const std::byte> bytes{ block };

        for (std::size_t size = 0; size < 16; ++size)
        {
            SCOPED_TRACE(size);

            auto result = BcDecoder::decodeBc2Block(
                bytes.first(size)
            );

            ASSERT_FALSE(result);

            EXPECT_EQ(
                result.error().code,
                core::ErrorCode::InvalidArgument
            );
        }
    }

    TEST_F(BcAlphaDecoderTests, Bc2RejectsOversizedBlock)
    {
        const std::array<std::byte, 17> block{};

        auto result = BcDecoder::decodeBc2Block(block);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidArgument
        );
    }

    TEST_F(BcAlphaDecoderTests, Bc3DecodesAlphaEndpointZero)
    {
        const auto block = createBc3Block(
            200,
            50,
            0
        );

        auto result = BcDecoder::decodeBc3Block(block);

        ASSERT_TRUE(result);

        const Rgba8 expected{ 255, 0, 0, 200 };

        for (const auto& pixel : result.value())
        {
            EXPECT_EQ(pixel, expected);
        }
    }

    TEST_F(BcAlphaDecoderTests, Bc3DecodesAlphaEndpointOne)
    {
        const auto block = createBc3Block(
            200,
            50,
            0x249249249249ull
        );

        auto result = BcDecoder::decodeBc3Block(block);

        ASSERT_TRUE(result);

        const Rgba8 expected{ 255, 0, 0, 50 };

        for (const auto& pixel : result.value())
        {
            EXPECT_EQ(pixel, expected);
        }
    }

    TEST_F(BcAlphaDecoderTests, Bc3DecodesEightAlphaPalette)
    {
        const auto block = createBc3Block(
            210,
            70,
            0xFAC688FAC688ull
        );

        auto result = BcDecoder::decodeBc3Block(block);

        ASSERT_TRUE(result);

        const std::array<std::uint8_t, 8> expected{
            210, 70, 190, 170,
            150, 130, 110, 90
        };

        for (std::size_t i = 0; i < 16; ++i)
        {
            SCOPED_TRACE(i);

            EXPECT_EQ(
                result.value()[i].a,
                expected[i % 8]
            );
        }
    }

    TEST_F(BcAlphaDecoderTests, Bc3DecodesSixAlphaPalette)
    {
        const auto block = createBc3Block(
            50,
            200,
            0xFAC688FAC688ull
        );

        auto result = BcDecoder::decodeBc3Block(block);

        ASSERT_TRUE(result);

        const std::array<std::uint8_t, 8> expected{
            50, 200, 80, 110,
            140, 170, 0, 255
        };

        for (std::size_t i = 0; i < 16; ++i)
        {
            SCOPED_TRACE(i);

            EXPECT_EQ(
                result.value()[i].a,
                expected[i % 8]
            );
        }
    }

    TEST_F(BcAlphaDecoderTests, Bc3HandlesEqualAlphaEndpoints)
    {
        const auto block = createBc3Block(
            128,
            128,
            0xFAC688FAC688ull
        );

        auto result = BcDecoder::decodeBc3Block(block);

        ASSERT_TRUE(result);

        const std::array<std::uint8_t, 8> expected{
            128, 128, 128, 128,
            128, 128, 0, 255
        };

        for (std::size_t i = 0; i < 16; ++i)
        {
            SCOPED_TRACE(i);

            EXPECT_EQ(
                result.value()[i].a,
                expected[i % 8]
            );
        }
    }
}