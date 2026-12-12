#include <gtest/gtest.h>
#include "../../fixtures/BinaryFixture.h"

#include <wow/formats/blp/BlpParser.h>
#include <wow/formats/blp/BlpDecoder.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace wow::formats::blp
{
    using assets::Rgba8;

    class BlpDecoderTests : public ::testing::Test
    {
    protected:

        std::vector<std::byte> m_data;

        void writeUint8(std::size_t offset, std::uint8_t value)
        {
            wow::tests::fixtures::writeUInt8(m_data, offset, value);
        }

        void writeUint32(std::size_t offset, std::uint32_t value)
        {
            wow::tests::fixtures::writeUInt32(m_data, offset, value);
        }

        void createBlp(
            std::uint8_t encoding,
            std::uint8_t alphaDepth,
            std::uint8_t alphaEncoding,
            std::uint32_t payloadSize,
            std::uint32_t width = 4,
            std::uint32_t height = 4
        )
        {
            m_data.assign(
                Blp2DataOffset + payloadSize,
                std::byte{ 0 }
            );

            writeUint32(0, Blp2Magic.value());
            writeUint32(4, 1);

            writeUint8(8, encoding);
            writeUint8(9, alphaDepth);
            writeUint8(10, alphaEncoding);
            writeUint8(11, 0);

            writeUint32(12, width);
            writeUint32(16, height);

            writeUint32(
                20,
                static_cast<std::uint32_t>(
                    Blp2DataOffset
                    )
            );

            writeUint32(84, payloadSize);
        }

        void writeRedEndpoint(
            std::size_t offset
        )
        {
            writeUint8(offset, 0x00);
            writeUint8(offset + 1, 0xF8);
        }

        void writePaletteEntry(
            std::uint8_t index,
            std::uint32_t color
        )
        {
            writeUint32(
                Blp2HeaderSize +
                static_cast<std::size_t>(index) * 4,
                color
            );
        }

        void writePayloadByte(
            std::size_t offset,
            std::uint8_t value
        )
        {
            writeUint8(
                Blp2DataOffset + offset,
                value
            );
        }

        void writeBgraPixel(
            std::size_t index,
            const Rgba8& pixel
        )
        {
            const auto offset = index * 4;

            writePayloadByte(offset, pixel.b);
            writePayloadByte(offset + 1, pixel.g);
            writePayloadByte(offset + 2, pixel.r);
            writePayloadByte(offset + 3, pixel.a);
        }
    };

    TEST_F(BlpDecoderTests, DecodesOpaqueBc1Texture)
    {
        createBlp(2, 0, 0, 8);

        writeRedEndpoint(Blp2DataOffset);

        auto texture = BlpParser::parse(m_data);

        ASSERT_TRUE(texture);

        auto image = BlpDecoder::decodeMipmap(
            texture.value()
        );

        ASSERT_TRUE(image);

        EXPECT_EQ(image.value().width(), 4u);
        EXPECT_EQ(image.value().height(), 4u);

        const Rgba8 expected{ 255, 0, 0, 255 };

        for (const auto& pixel : image.value().pixels())
        {
            EXPECT_EQ(pixel, expected);
        }
    }

    TEST_F(BlpDecoderTests, DecodesBc1OneBitAlpha)
    {
        createBlp(2, 1, 0, 8);

        // Both color endpoints are zero.
        // Every pixel selects palette index 3.
        writeUint32(
            Blp2DataOffset + 4,
            0xFFFFFFFFu
        );

        auto texture = BlpParser::parse(m_data);

        ASSERT_TRUE(texture);

        auto image = BlpDecoder::decodeMipmap(
            texture.value()
        );

        ASSERT_TRUE(image);

        const Rgba8 expected{ 0, 0, 0, 0 };

        for (const auto& pixel : image.value().pixels())
        {
            EXPECT_EQ(pixel, expected);
        }
    }

    TEST_F(BlpDecoderTests, SelectsOpaqueBc1AlphaMode)
    {
        createBlp(2, 0, 0, 8);

        writeUint32(
            Blp2DataOffset + 4,
            0xFFFFFFFFu
        );

        auto texture = BlpParser::parse(m_data);

        ASSERT_TRUE(texture);

        auto image = BlpDecoder::decodeMipmap(
            texture.value()
        );

        ASSERT_TRUE(image);

        const Rgba8 expected{ 0, 0, 0, 255 };

        for (const auto& pixel : image.value().pixels())
        {
            EXPECT_EQ(pixel, expected);
        }
    }

    TEST_F(BlpDecoderTests, DecodesBc2Texture)
    {
        createBlp(2, 4, 1, 16);

        for (std::size_t i = 0; i < 8; ++i)
        {
            writeUint8(
                Blp2DataOffset + i,
                0x88
            );
        }

        writeRedEndpoint(Blp2DataOffset + 8);

        auto texture = BlpParser::parse(m_data);

        ASSERT_TRUE(texture);

        auto image = BlpDecoder::decodeMipmap(
            texture.value()
        );

        ASSERT_TRUE(image);

        const Rgba8 expected{ 255, 0, 0, 136 };

        for (const auto& pixel : image.value().pixels())
        {
            EXPECT_EQ(pixel, expected);
        }
    }

    TEST_F(BlpDecoderTests, DecodesBc3Texture)
    {
        createBlp(2, 8, 7, 16);

        writeUint8(Blp2DataOffset, 128);

        writeRedEndpoint(Blp2DataOffset + 8);

        auto texture = BlpParser::parse(m_data);

        ASSERT_TRUE(texture);

        auto image = BlpDecoder::decodeMipmap(
            texture.value()
        );

        ASSERT_TRUE(image);

        const Rgba8 expected{ 255, 0, 0, 128 };

        for (const auto& pixel : image.value().pixels())
        {
            EXPECT_EQ(pixel, expected);
        }
    }

    TEST_F(BlpDecoderTests, DecodesSelectedMipmap)
    {
        createBlp(2, 0, 0, 8);

        m_data.resize(
            Blp2DataOffset + 24,
            std::byte{ 0 }
        );

        writeUint8(11, 1);

        writeUint32(
            24,
            static_cast<std::uint32_t>(
                Blp2DataOffset + 8
                )
        );

        writeUint32(
            28,
            static_cast<std::uint32_t>(
                Blp2DataOffset + 16
                )
        );

        writeUint32(88, 8);
        writeUint32(92, 8);

        // Mipmap 0: red, 4 x 4.
        writeRedEndpoint(Blp2DataOffset);

        // Mipmap 1: green, 2 x 2.
        writeUint8(Blp2DataOffset + 8, 0xE0);
        writeUint8(Blp2DataOffset + 9, 0x07);

        // Mipmap 2: blue, 1 x 1.
        writeUint8(Blp2DataOffset + 16, 0x1F);
        writeUint8(Blp2DataOffset + 17, 0x00);

        auto texture = BlpParser::parse(m_data);

        ASSERT_TRUE(texture);

        auto image = BlpDecoder::decodeMipmap(
            texture.value(),
            1
        );

        ASSERT_TRUE(image);

        EXPECT_EQ(image.value().width(), 2u);
        EXPECT_EQ(image.value().height(), 2u);
        EXPECT_EQ(image.value().pixelCount(), 4u);

        const Rgba8 green{ 0, 255, 0, 255 };

        for (const auto& pixel : image.value().pixels())
        {
            EXPECT_EQ(pixel, green);
        }

        auto smallest = BlpDecoder::decodeMipmap(
            texture.value(),
            2
        );

        ASSERT_TRUE(smallest);

        EXPECT_EQ(smallest.value().width(), 1u);
        EXPECT_EQ(smallest.value().height(), 1u);
        EXPECT_EQ(smallest.value().pixelCount(), 1u);

        const Rgba8 blue{ 0, 0, 255, 255 };

        EXPECT_EQ(smallest.value().pixels()[0], blue);
    }

    TEST_F(BlpDecoderTests, RejectsInvalidMipmapLevel)
    {
        createBlp(2, 0, 0, 8);

        auto texture = BlpParser::parse(m_data);

        ASSERT_TRUE(texture);

        auto image = BlpDecoder::decodeMipmap(
            texture.value(),
            1
        );

        ASSERT_FALSE(image);

        EXPECT_EQ(
            image.error().code,
            core::ErrorCode::OutOfBounds
        );
    }

    TEST_F(BlpDecoderTests, DecodesBgraWithAlpha)
    {
        createBlp(3, 8, 0, 4, 1, 1);

        const Rgba8 expected{ 10, 20, 30, 128 };

        writeBgraPixel(0, expected);

        auto texture = BlpParser::parse(m_data);

        ASSERT_TRUE(texture);

        auto image = BlpDecoder::decodeMipmap(
            texture.value()
        );

        ASSERT_TRUE(image);

        EXPECT_EQ(image.value().width(), 1u);
        EXPECT_EQ(image.value().height(), 1u);

        ASSERT_EQ(image.value().pixelCount(), 1u);

        EXPECT_EQ(
            image.value().pixels()[0],
            expected
        );
    }

    TEST_F(BlpDecoderTests, DecodesOpaqueBgra)
    {
        createBlp(3, 0, 0, 4, 1, 1);

        writeBgraPixel(
            0,
            Rgba8{ 10, 20, 30, 0 }
        );

        auto texture = BlpParser::parse(m_data);

        ASSERT_TRUE(texture);

        auto image = BlpDecoder::decodeMipmap(
            texture.value()
        );

        ASSERT_TRUE(image);

        const Rgba8 expected{ 10, 20, 30, 255 };

        EXPECT_EQ(
            image.value().pixels()[0],
            expected
        );
    }

    TEST_F(BlpDecoderTests, PreservesBgraPixelOrder)
    {
        createBlp(3, 8, 0, 24, 3, 2);

        const std::array<Rgba8, 6> expected{
            Rgba8{255, 0,   0,   255},
            Rgba8{0,   255, 0,   128},
            Rgba8{0,   0,   255, 64},
            Rgba8{255, 255, 0,   32},
            Rgba8{0,   255, 255, 0},
            Rgba8{255, 0,   255, 255}
        };

        for (std::size_t i = 0;
            i < expected.size();
            ++i)
        {
            writeBgraPixel(i, expected[i]);
        }

        auto texture = BlpParser::parse(m_data);

        ASSERT_TRUE(texture);

        auto image = BlpDecoder::decodeMipmap(
            texture.value()
        );

        ASSERT_TRUE(image);

        EXPECT_EQ(image.value().width(), 3u);
        EXPECT_EQ(image.value().height(), 2u);

        ASSERT_EQ(
            image.value().pixelCount(),
            expected.size()
        );

        for (std::size_t i = 0;
            i < expected.size();
            ++i)
        {
            SCOPED_TRACE(i);

            EXPECT_EQ(
                image.value().pixels()[i],
                expected[i]
            );
        }
    }

    TEST_F(BlpDecoderTests, DecodesSelectedBgraMipmap)
    {
        createBlp(3, 8, 0, 16, 2, 2);

        m_data.resize(
            Blp2DataOffset + 20,
            std::byte{ 0 }
        );

        writeUint8(11, 1);

        writeUint32(
            24,
            static_cast<std::uint32_t>(
                Blp2DataOffset + 16
                )
        );

        writeUint32(88, 4);

        // Four red pixels in mipmap 0.
        for (std::size_t i = 0; i < 4; ++i)
        {
            writeBgraPixel(
                i,
                Rgba8{ 255, 0, 0, 255 }
            );
        }

        // One blue pixel in mipmap 1.
        const Rgba8 expected{ 0, 0, 255, 128 };

        writeBgraPixel(4, expected);

        auto texture = BlpParser::parse(m_data);

        ASSERT_TRUE(texture);

        auto image = BlpDecoder::decodeMipmap(
            texture.value(),
            1
        );

        ASSERT_TRUE(image);

        EXPECT_EQ(image.value().width(), 1u);
        EXPECT_EQ(image.value().height(), 1u);

        ASSERT_EQ(image.value().pixelCount(), 1u);

        EXPECT_EQ(
            image.value().pixels()[0],
            expected
        );
    }

    TEST_F(BlpDecoderTests, DecodesIndexedWithoutAlpha)
    {
        createBlp(1, 0, 0, 4, 2, 2);

        writePaletteEntry(0, 0x00FF0000u);
        writePaletteEntry(1, 0x0000FF00u);
        writePaletteEntry(128, 0x000000FFu);
        writePaletteEntry(255, 0x00FFFFFFu);

        writePayloadByte(0, 0);
        writePayloadByte(1, 1);
        writePayloadByte(2, 128);
        writePayloadByte(3, 255);

        auto texture = BlpParser::parse(m_data);

        ASSERT_TRUE(texture);

        auto image = BlpDecoder::decodeMipmap(
            texture.value()
        );

        ASSERT_TRUE(image);

        const std::array<Rgba8, 4> expected{
            Rgba8{255, 0,   0,   255},
            Rgba8{0,   255, 0,   255},
            Rgba8{0,   0,   255, 255},
            Rgba8{255, 255, 255, 255}
        };

        ASSERT_EQ(
            image.value().pixelCount(),
            expected.size()
        );

        for (std::size_t i = 0;
            i < expected.size();
            ++i)
        {
            EXPECT_EQ(
                image.value().pixels()[i],
                expected[i]
            );
        }
    }

    TEST_F(BlpDecoderTests, IgnoresPaletteAlphaByte)
    {
        createBlp(1, 0, 0, 2, 2, 1);

        writePaletteEntry(0, 0x00102030u);
        writePaletteEntry(1, 0xFF102030u);

        writePayloadByte(0, 0);
        writePayloadByte(1, 1);

        auto texture = BlpParser::parse(m_data);

        ASSERT_TRUE(texture);

        auto image = BlpDecoder::decodeMipmap(
            texture.value()
        );

        ASSERT_TRUE(image);

        const Rgba8 expected{ 16, 32, 48, 255 };

        EXPECT_EQ(image.value().pixels()[0], expected);
        EXPECT_EQ(image.value().pixels()[1], expected);
    }

    TEST_F(BlpDecoderTests, DecodesIndexedOneBitAlpha)
    {
        // Eight indices and one alpha byte.
        createBlp(1, 1, 0, 9, 8, 1);

        writePaletteEntry(0, 0x00FF0000u);

        writePayloadByte(8, 0xB2);

        auto texture = BlpParser::parse(m_data);

        ASSERT_TRUE(texture);

        auto image = BlpDecoder::decodeMipmap(
            texture.value()
        );

        ASSERT_TRUE(image);

        const std::array<std::uint8_t, 8> expected{
            0, 255, 0, 0, 255, 255, 0, 255
        };

        ASSERT_EQ(
            image.value().pixelCount(),
            expected.size()
        );

        for (std::size_t i = 0;
            i < expected.size();
            ++i)
        {
            const Rgba8 pixel{
                255, 0, 0, expected[i]
            };

            SCOPED_TRACE(i);

            EXPECT_EQ(
                image.value().pixels()[i],
                pixel
            );
        }
    }

    TEST_F(BlpDecoderTests, DecodesPartialOneBitAlphaByte)
    {
        // Nine indices and two alpha bytes.
        createBlp(1, 1, 0, 11, 3, 3);

        writePaletteEntry(0, 0x0000FF00u);

        writePayloadByte(9, 0x80);
        writePayloadByte(10, 0xFF);

        auto texture = BlpParser::parse(m_data);

        ASSERT_TRUE(texture);

        auto image = BlpDecoder::decodeMipmap(
            texture.value()
        );

        ASSERT_TRUE(image);

        const std::array<std::uint8_t, 9> expected{
            0, 0, 0, 0, 0, 0, 0, 255, 255
        };

        ASSERT_EQ(
            image.value().pixelCount(),
            expected.size()
        );

        for (std::size_t i = 0;
            i < expected.size();
            ++i)
        {
            EXPECT_EQ(
                image.value().pixels()[i].a,
                expected[i]
            );
        }
    }

    TEST_F(BlpDecoderTests, DecodesAllFourBitAlphaValues)
    {
        // Sixteen indices and eight alpha bytes.
        createBlp(1, 4, 0, 24, 4, 4);

        writePaletteEntry(0, 0x00FFFFFFu);

        for (std::size_t i = 0; i < 8; ++i)
        {
            const auto low = i * 2;
            const auto high = low + 1;

            const auto packed =
                static_cast<std::uint8_t>(
                    low | (high << 4)
                    );

            writePayloadByte(
                16 + i,
                packed
            );
        }

        auto texture = BlpParser::parse(m_data);

        ASSERT_TRUE(texture);

        auto image = BlpDecoder::decodeMipmap(
            texture.value()
        );

        ASSERT_TRUE(image);

        ASSERT_EQ(image.value().pixelCount(), 16u);

        for (std::size_t i = 0; i < 16; ++i)
        {
            const Rgba8 expected{
                255,
                255,
                255,
                static_cast<std::uint8_t>(i * 17)
            };

            SCOPED_TRACE(i);

            EXPECT_EQ(
                image.value().pixels()[i],
                expected
            );
        }
    }

    TEST_F(BlpDecoderTests, DecodesPartialFourBitAlphaByte)
    {
        // Three indices and two alpha bytes.
        createBlp(1, 4, 0, 5, 3, 1);

        writePaletteEntry(0, 0x000000FFu);

        writePayloadByte(3, 0xA3);
        writePayloadByte(4, 0xF5);

        auto texture = BlpParser::parse(m_data);

        ASSERT_TRUE(texture);

        auto image = BlpDecoder::decodeMipmap(
            texture.value()
        );

        ASSERT_TRUE(image);

        const std::array<std::uint8_t, 3> expected{
            51, 170, 85
        };

        ASSERT_EQ(
            image.value().pixelCount(),
            expected.size()
        );

        for (std::size_t i = 0;
            i < expected.size();
            ++i)
        {
            EXPECT_EQ(
                image.value().pixels()[i].a,
                expected[i]
            );
        }
    }

    TEST_F(BlpDecoderTests, DecodesAllEightBitAlphaValues)
    {
        // 256 indices and 256 alpha bytes.
        createBlp(1, 8, 0, 512, 16, 16);

        writePaletteEntry(0, 0x00102030u);

        for (std::size_t i = 0; i < 256; ++i)
        {
            writePayloadByte(
                256 + i,
                static_cast<std::uint8_t>(i)
            );
        }

        auto texture = BlpParser::parse(m_data);

        ASSERT_TRUE(texture);

        auto image = BlpDecoder::decodeMipmap(
            texture.value()
        );

        ASSERT_TRUE(image);

        ASSERT_EQ(image.value().pixelCount(), 256u);

        for (std::size_t i = 0; i < 256; ++i)
        {
            const Rgba8 expected{
                16,
                32,
                48,
                static_cast<std::uint8_t>(i)
            };

            SCOPED_TRACE(i);

            EXPECT_EQ(
                image.value().pixels()[i],
                expected
            );
        }
    }

    TEST_F(BlpDecoderTests, DecodesIndependentColorAndAlpha)
    {
        createBlp(1, 8, 0, 8, 2, 2);

        writePaletteEntry(0, 0x00FF0000u);
        writePaletteEntry(1, 0x0000FF00u);
        writePaletteEntry(2, 0x000000FFu);

        // Palette indices.
        writePayloadByte(0, 2);
        writePayloadByte(1, 0);
        writePayloadByte(2, 2);
        writePayloadByte(3, 1);

        // Independent alpha values.
        writePayloadByte(4, 0);
        writePayloadByte(5, 64);
        writePayloadByte(6, 128);
        writePayloadByte(7, 255);

        auto texture = BlpParser::parse(m_data);

        ASSERT_TRUE(texture);

        auto image = BlpDecoder::decodeMipmap(
            texture.value()
        );

        ASSERT_TRUE(image);

        const std::array<Rgba8, 4> expected{
            Rgba8{0,   0,   255, 0},
            Rgba8{255, 0,   0,   64},
            Rgba8{0,   0,   255, 128},
            Rgba8{0,   255, 0,   255}
        };

        ASSERT_EQ(
            image.value().pixelCount(),
            expected.size()
        );

        for (std::size_t i = 0;
            i < expected.size();
            ++i)
        {
            EXPECT_EQ(
                image.value().pixels()[i],
                expected[i]
            );
        }
    }

    TEST_F(BlpDecoderTests, DecodesSelectedIndexedMipmap)
    {
        // Base mipmap: 2 x 2.
        // Four indices and two alpha bytes.
        createBlp(1, 4, 0, 6, 2, 2);

        m_data.resize(
            Blp2DataOffset + 8,
            std::byte{ 0 }
        );

        writeUint8(11, 1);

        writeUint32(
            24,
            static_cast<std::uint32_t>(
                Blp2DataOffset + 6
                )
        );

        writeUint32(88, 2);

        writePaletteEntry(0, 0x00FF0000u);
        writePaletteEntry(1, 0x000000FFu);

        // Mipmap 0: opaque red pixels.
        writePayloadByte(4, 0xFF);
        writePayloadByte(5, 0xFF);

        // Mipmap 1: one blue pixel.
        writePayloadByte(6, 1);

        // Low nibble = 8, alpha = 136.
        writePayloadByte(7, 0xF8);

        auto texture = BlpParser::parse(m_data);

        ASSERT_TRUE(texture);

        auto image = BlpDecoder::decodeMipmap(
            texture.value(),
            1
        );

        ASSERT_TRUE(image);

        EXPECT_EQ(image.value().width(), 1u);
        EXPECT_EQ(image.value().height(), 1u);

        ASSERT_EQ(image.value().pixelCount(), 1u);

        const Rgba8 expected{ 0, 0, 255, 136 };

        EXPECT_EQ(
            image.value().pixels()[0],
            expected
        );
    }
}