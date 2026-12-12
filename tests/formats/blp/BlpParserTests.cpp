#include <gtest/gtest.h>
#include "../../fixtures/BinaryFixture.h"

#include <wow/formats/blp/BlpParser.h>

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace wow::formats::blp
{
    class BlpParserTests : public ::testing::Test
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

        void SetUp() override
        {
            m_data.resize(1172, std::byte{ 0 });

            // Magic: BLP2
            writeUint8(0, 0x42);
            writeUint8(1, 0x4C);
            writeUint8(2, 0x50);
            writeUint8(3, 0x32);

            // Content type: Direct
            writeUint32(4, 1);

            // Encoding: DXT5
            writeUint8(8, 2);
            writeUint8(9, 8);
            writeUint8(10, 7);
            writeUint8(11, 1);

            // Dimensions: 8 x 8
            writeUint32(12, 8);
            writeUint32(16, 8);

            // Mipmap offsets
            writeUint32(20, 1172);
            writeUint32(24, 1236);
            writeUint32(28, 1252);
            writeUint32(32, 1268);

            // Mipmap sizes
            writeUint32(84, 64);
            writeUint32(88, 16);
            writeUint32(92, 16);
            writeUint32(96, 16);
        }
    };

    TEST_F(BlpParserTests, ParsesValidHeader)
    {
        auto result = BlpParser::parseHeader(m_data);

        ASSERT_TRUE(result);

        const auto& header = result.value();

        EXPECT_EQ(header.magic, Blp2Magic);
        EXPECT_EQ(header.type, BlpContentType::Direct);
        EXPECT_EQ(header.encoding, BlpEncoding::Dxt);

        EXPECT_EQ(header.alphaDepth, 8u);
        EXPECT_EQ(header.alphaEncoding, 7u);
        EXPECT_EQ(header.hasMipmaps, 1u);

        EXPECT_EQ(header.width, 8u);
        EXPECT_EQ(header.height, 8u);
    }

    TEST_F(BlpParserTests, ParsesMipmapOffsets)
    {
        auto result = BlpParser::parseHeader(m_data);

        ASSERT_TRUE(result);

        const auto& offsets =
            result.value().mipmapOffsets;

        EXPECT_EQ(offsets[0], 1172u);
        EXPECT_EQ(offsets[1], 1236u);
        EXPECT_EQ(offsets[2], 1252u);
        EXPECT_EQ(offsets[3], 1268u);

        for (std::size_t i = 4; i < offsets.size(); ++i)
        {
            EXPECT_EQ(offsets[i], 0u);
        }
    }

    TEST_F(BlpParserTests, ParsesMipmapSizes)
    {
        auto result = BlpParser::parseHeader(m_data);

        ASSERT_TRUE(result);

        const auto& sizes =
            result.value().mipmapSizes;

        EXPECT_EQ(sizes[0], 64u);
        EXPECT_EQ(sizes[1], 16u);
        EXPECT_EQ(sizes[2], 16u);
        EXPECT_EQ(sizes[3], 16u);

        for (std::size_t i = 4; i < sizes.size(); ++i)
        {
            EXPECT_EQ(sizes[i], 0u);
        }
    }

    TEST_F(BlpParserTests, CountsMipmaps)
    {
        auto result = BlpParser::parseHeader(m_data);

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value().mipmapCount(), 4u);
    }

    TEST_F(BlpParserTests, ParsesPaletteEntries)
    {
        writeUint32(148, 0xFF112233u);
        writeUint32(152, 0x80445566u);

        // Final palette entry
        writeUint32(1168, 0x00778899u);

        auto result = BlpParser::parseHeader(m_data);

        ASSERT_TRUE(result);

        const auto& palette = result.value().palette;

        EXPECT_EQ(palette[0], 0xFF112233u);
        EXPECT_EQ(palette[1], 0x80445566u);
        EXPECT_EQ(palette[255], 0x00778899u);
    }

    TEST_F(BlpParserTests, AcceptsRectangularDimensions)
    {
        writeUint32(12, 512);
        writeUint32(16, 256);

        auto result = BlpParser::parseHeader(m_data);

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value().width, 512u);
        EXPECT_EQ(result.value().height, 256u);
    }

    TEST_F(BlpParserTests, AcceptsNonPowerOfTwoDimensions)
    {
        writeUint32(12, 300);
        writeUint32(16, 150);

        auto result = BlpParser::parseHeader(m_data);

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value().width, 300u);
        EXPECT_EQ(result.value().height, 150u);
    }

    TEST_F(BlpParserTests, AcceptsPalettizedEncoding)
    {
        writeUint8(8, 1);

        auto result = BlpParser::parseHeader(m_data);

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value().encoding,
            BlpEncoding::Palettized
        );
    }

    TEST_F(BlpParserTests, AcceptsBgraEncoding)
    {
        writeUint8(8, 3);

        auto result = BlpParser::parseHeader(m_data);

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value().encoding,
            BlpEncoding::Bgra
        );
    }

    TEST_F(BlpParserTests, PreservesRawMipmapFlag)
    {
        writeUint8(11, 2);

        auto result = BlpParser::parseHeader(m_data);

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value().hasMipmaps, 2u);
    }

    TEST_F(BlpParserTests, AcceptsSingleMipmapHeader)
    {
        writeUint8(11, 0);

        for (std::size_t i = 1; i < 16; ++i)
        {
            writeUint32(20 + i * 4, 0);
            writeUint32(84 + i * 4, 0);
        }

        auto result = BlpParser::parseHeader(m_data);

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value().hasMipmaps, 0u);
        EXPECT_EQ(result.value().mipmapCount(), 1u);
    }

    TEST_F(BlpParserTests, RejectsInvalidMagic)
    {
        writeUint8(0, 0);

        auto result = BlpParser::parseHeader(m_data);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidMagic
        );

        ASSERT_TRUE(result.error().offset.has_value());
        EXPECT_EQ(*result.error().offset, 0u);
    }

    TEST_F(BlpParserTests, RejectsUnsupportedContentType)
    {
        writeUint32(4, 0);

        auto result = BlpParser::parseHeader(m_data);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::UnsupportedFormat
        );

        ASSERT_TRUE(result.error().offset.has_value());
        EXPECT_EQ(*result.error().offset, 4u);
    }

    TEST_F(BlpParserTests, RejectsUnsupportedEncoding)
    {
        writeUint8(8, 255);

        auto result = BlpParser::parseHeader(m_data);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::UnsupportedFormat
        );

        ASSERT_TRUE(result.error().offset.has_value());
        EXPECT_EQ(*result.error().offset, 8u);
    }

    TEST_F(BlpParserTests, RejectsZeroWidth)
    {
        writeUint32(12, 0);

        auto result = BlpParser::parseHeader(m_data);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidData
        );

        ASSERT_TRUE(result.error().offset.has_value());
        EXPECT_EQ(*result.error().offset, 12u);
    }

    TEST_F(BlpParserTests, RejectsZeroHeight)
    {
        writeUint32(16, 0);

        auto result = BlpParser::parseHeader(m_data);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidData
        );

        ASSERT_TRUE(result.error().offset.has_value());
        EXPECT_EQ(*result.error().offset, 16u);
    }

    TEST_F(BlpParserTests, RejectsEmptyInput)
    {
        auto result = BlpParser::parseHeader(
            std::span<const std::byte>{}
        );

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::OutOfBounds
        );
    }

    TEST_F(BlpParserTests, RejectsEveryTruncatedHeader)
    {
        const std::span<const std::byte> data{ m_data };

        for (std::size_t size = 0;
            size < data.size();
            ++size)
        {
            SCOPED_TRACE(size);

            auto result = BlpParser::parseHeader(
                data.first(size)
            );

            ASSERT_FALSE(result);

            EXPECT_EQ(
                result.error().code,
                core::ErrorCode::OutOfBounds
            );
        }
    }
}