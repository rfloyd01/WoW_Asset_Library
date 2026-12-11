#include <gtest/gtest.h>

#include <wow/formats/blp/BlpParser.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <span>
#include <utility>
#include <vector>

namespace wow::formats::blp
{
    class BlpTextureTests : public ::testing::Test
    {
    protected:

        using TextureFormat = assets::TextureFormat;
        using ErrorCode = core::ErrorCode;

        std::vector<std::byte> m_data;

        void writeUint8(
            std::size_t offset,
            std::uint8_t value
        )
        {
            m_data.at(offset) =
                static_cast<std::byte>(value);
        }

        void writeUint32(
            std::size_t offset,
            std::uint32_t value
        )
        {
            for (std::size_t i = 0; i < 4; ++i)
            {
                m_data.at(offset + i) =
                    static_cast<std::byte>(
                        (value >> (i * 8)) & 0xFFu
                        );
            }
        }

        void createHeader(
            std::uint32_t width,
            std::uint32_t height,
            std::uint8_t encoding,
            std::uint8_t alphaDepth,
            std::uint8_t alphaEncoding,
            std::uint8_t hasMipmaps = 1
        )
        {
            m_data.assign(1172, std::byte{ 0 });

            // Magic: BLP2
            writeUint8(0, 0x42);
            writeUint8(1, 0x4C);
            writeUint8(2, 0x50);
            writeUint8(3, 0x32);

            // Direct content.
            writeUint32(4, 1);

            writeUint8(8, encoding);
            writeUint8(9, alphaDepth);
            writeUint8(10, alphaEncoding);
            writeUint8(11, hasMipmaps);

            writeUint32(12, width);
            writeUint32(16, height);
        }

        void addMipmap(
            std::size_t level,
            std::uint32_t size,
            std::byte fillValue,
            std::size_t padding = 0
        )
        {
            m_data.resize(
                m_data.size() + padding,
                std::byte{ 0 }
            );

            const auto offset =
                static_cast<std::uint32_t>(
                    m_data.size()
                    );

            writeUint32(20 + level * 4, offset);
            writeUint32(84 + level * 4, size);

            m_data.resize(
                m_data.size() + size,
                fillValue
            );
        }

        void SetUp() override
        {
            // Default texture:
            // 8 x 8 BC3 with a complete mip chain.

            createHeader(8, 8, 2, 8, 7);

            addMipmap(0, 64, std::byte{ 0x11 });
            addMipmap(1, 16, std::byte{ 0x22 });
            addMipmap(2, 16, std::byte{ 0x33 });
            addMipmap(3, 16, std::byte{ 0x44 });
        }
    };

    TEST_F(BlpTextureTests, ParsesCompleteTexture)
    {
        auto result = BlpParser::parse(m_data);

        ASSERT_TRUE(result);

        const auto& texture = result.value();

        EXPECT_EQ(texture.format(), TextureFormat::BC3);
        EXPECT_EQ(texture.width(), 8u);
        EXPECT_EQ(texture.height(), 8u);
        EXPECT_EQ(texture.mipmapCount(), 4u);
        EXPECT_EQ(texture.dataSize(), 112u);
    }

    TEST_F(BlpTextureTests, PreservesNativeHeader)
    {
        auto result = BlpParser::parse(m_data);

        ASSERT_TRUE(result);

        const auto& header = result.value().header();

        EXPECT_EQ(header.magic, Blp2Magic);
        EXPECT_EQ(header.alphaDepth, 8u);
        EXPECT_EQ(header.alphaEncoding, 7u);

        EXPECT_EQ(header.mipmapOffsets[0], 1172u);
        EXPECT_EQ(header.mipmapOffsets[1], 1236u);
        EXPECT_EQ(header.mipmapOffsets[2], 1252u);
        EXPECT_EQ(header.mipmapOffsets[3], 1268u);
    }

    TEST_F(BlpTextureTests, CalculatesMipmapDimensions)
    {
        auto result = BlpParser::parse(m_data);

        ASSERT_TRUE(result);

        const auto mipmaps = result.value().mipmaps();

        ASSERT_EQ(mipmaps.size(), 4u);

        for (std::size_t i = 0; i < mipmaps.size(); ++i)
        {
            SCOPED_TRACE(i);

            EXPECT_EQ(mipmaps[i].level, i);
            EXPECT_EQ(mipmaps[i].width, 8u >> i);
            EXPECT_EQ(mipmaps[i].height, 8u >> i);
        }
    }

    TEST_F(BlpTextureTests, CalculatesOwnedBufferOffsets)
    {
        auto result = BlpParser::parse(m_data);

        ASSERT_TRUE(result);

        const auto mipmaps = result.value().mipmaps();

        ASSERT_EQ(mipmaps.size(), 4u);

        EXPECT_EQ(mipmaps[0].offset, 0u);
        EXPECT_EQ(mipmaps[1].offset, 64u);
        EXPECT_EQ(mipmaps[2].offset, 80u);
        EXPECT_EQ(mipmaps[3].offset, 96u);

        EXPECT_EQ(mipmaps[0].size, 64u);
        EXPECT_EQ(mipmaps[1].size, 16u);
        EXPECT_EQ(mipmaps[2].size, 16u);
        EXPECT_EQ(mipmaps[3].size, 16u);
    }

    TEST_F(BlpTextureTests, PreservesEveryPayloadByte)
    {
        auto result = BlpParser::parse(m_data);

        ASSERT_TRUE(result);

        const auto& texture = result.value();

        for (std::size_t i = 0;
            i < texture.mipmapCount();
            ++i)
        {
            SCOPED_TRACE(i);

            auto mipmap = texture.mipmapData(i);

            ASSERT_TRUE(mipmap);

            const auto expected =
                static_cast<std::byte>((i + 1) * 0x11);

            EXPECT_TRUE(
                std::all_of(
                    mipmap.value().begin(),
                    mipmap.value().end(),
                    [expected](std::byte value)
                    {
                        return value == expected;
                    }
                )
            );
        }
    }

    TEST_F(BlpTextureTests, MipmapAccessDoesNotCopy)
    {
        auto result = BlpParser::parse(m_data);

        ASSERT_TRUE(result);

        const auto& texture = result.value();

        auto mipmap = texture.mipmapData(1);

        ASSERT_TRUE(mipmap);

        EXPECT_EQ(
            mipmap.value().data(),
            texture.data().data() + 64
        );

        EXPECT_EQ(mipmap.value().size(), 16u);
    }

    TEST_F(BlpTextureTests, RejectsInvalidMipmapAccess)
    {
        auto result = BlpParser::parse(m_data);

        ASSERT_TRUE(result);

        auto mipmap = result.value().mipmapData(4);

        ASSERT_FALSE(mipmap);

        EXPECT_EQ(
            mipmap.error().code,
            ErrorCode::OutOfBounds
        );
    }

    TEST_F(BlpTextureTests, OwnsIndependentPayload)
    {
        auto result = BlpParser::parse(m_data);

        ASSERT_TRUE(result);

        // Overwrite the original source data.
        std::fill(
            m_data.begin(),
            m_data.end(),
            std::byte{ 0xFF }
        );

        // Release the original source allocation.
        std::vector<std::byte>{}.swap(m_data);

        auto mipmap = result.value().mipmapData(0);

        ASSERT_TRUE(mipmap);
        ASSERT_EQ(mipmap.value().size(), 64u);

        EXPECT_TRUE(
            std::all_of(
                mipmap.value().begin(),
                mipmap.value().end(),
                [](std::byte value)
                {
                    return value == std::byte{ 0x11 };
                }
            )
        );
    }

    TEST_F(BlpTextureTests, SupportsIndependentCopies)
    {
        auto result = BlpParser::parse(m_data);

        ASSERT_TRUE(result);

        const auto& original = result.value();

        auto copy = original;

        EXPECT_EQ(copy.format(), original.format());
        EXPECT_EQ(copy.dataSize(), original.dataSize());
        EXPECT_EQ(
            copy.mipmapCount(),
            original.mipmapCount()
        );

        EXPECT_NE(
            copy.data().data(),
            original.data().data()
        );

        EXPECT_TRUE(
            std::equal(
                copy.data().begin(),
                copy.data().end(),
                original.data().begin(),
                original.data().end()
            )
        );

        auto mipmap = copy.mipmapData(1);

        ASSERT_TRUE(mipmap);

        EXPECT_EQ(
            mipmap.value().data(),
            copy.data().data() + 64
        );
    }

    TEST_F(BlpTextureTests, SupportsMoveConstruction)
    {
        auto result = BlpParser::parse(m_data);

        ASSERT_TRUE(result);

        auto original = std::move(result).value();

        const auto* originalAddress =
            original.data().data();

        auto moved = std::move(original);

        EXPECT_EQ(moved.dataSize(), 112u);
        EXPECT_EQ(moved.mipmapCount(), 4u);

        EXPECT_EQ(
            moved.data().data(),
            originalAddress
        );

        auto mipmap = moved.mipmapData(2);

        ASSERT_TRUE(mipmap);

        EXPECT_EQ(
            mipmap.value().data(),
            moved.data().data() + 80
        );

        EXPECT_EQ(
            mipmap.value().front(),
            std::byte{ 0x33 }
        );
    }

    TEST_F(BlpTextureTests, ParsesOpaqueBC1)
    {
        createHeader(4, 4, 2, 0, 0);
        addMipmap(0, 8, std::byte{ 0x11 });

        auto result = BlpParser::parse(m_data);

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value().format(), TextureFormat::BC1);
        EXPECT_EQ(result.value().dataSize(), 8u);
    }

    TEST_F(BlpTextureTests, ParsesBC1WithAlpha)
    {
        createHeader(4, 4, 2, 1, 0);
        addMipmap(0, 8, std::byte{ 0x11 });

        auto result = BlpParser::parse(m_data);

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value().format(), TextureFormat::BC1);
        EXPECT_EQ(result.value().header().alphaDepth, 1u);
    }

    TEST_F(BlpTextureTests, ParsesBC2)
    {
        createHeader(4, 4, 2, 4, 1);
        addMipmap(0, 16, std::byte{ 0x11 });

        auto result = BlpParser::parse(m_data);

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value().format(), TextureFormat::BC2);
        EXPECT_EQ(result.value().dataSize(), 16u);
    }

    TEST_F(BlpTextureTests, ParsesBGRA8)
    {
        createHeader(4, 4, 3, 8, 0);
        addMipmap(0, 64, std::byte{ 0x11 });

        auto result = BlpParser::parse(m_data);

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value().format(),
            TextureFormat::BGRA8
        );

        EXPECT_EQ(result.value().dataSize(), 64u);
    }

    TEST_F(BlpTextureTests, ParsesIndexedWithoutAlpha)
    {
        createHeader(4, 4, 1, 0, 0);
        addMipmap(0, 16, std::byte{ 0x11 });

        auto result = BlpParser::parse(m_data);

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value().format(),
            TextureFormat::Indexed8
        );

        EXPECT_EQ(result.value().dataSize(), 16u);
    }

    TEST_F(BlpTextureTests, ParsesIndexedWithOneBitAlpha)
    {
        createHeader(3, 3, 1, 1, 0);

        // 9 indices + ceil(9 / 8) alpha bytes.
        addMipmap(0, 11, std::byte{ 0x11 });

        auto result = BlpParser::parse(m_data);

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value().format(),
            TextureFormat::Indexed8
        );

        EXPECT_EQ(result.value().dataSize(), 11u);
    }

    TEST_F(BlpTextureTests, ParsesIndexedWithFourBitAlpha)
    {
        createHeader(3, 3, 1, 4, 0);

        // 9 indices + ceil(9 * 4 / 8) alpha bytes.
        addMipmap(0, 14, std::byte{ 0x11 });

        auto result = BlpParser::parse(m_data);

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value().format(),
            TextureFormat::Indexed8
        );

        EXPECT_EQ(result.value().dataSize(), 14u);
    }

    TEST_F(BlpTextureTests, ParsesIndexedWithEightBitAlpha)
    {
        createHeader(3, 3, 1, 8, 0);

        // 9 indices + 9 alpha bytes.
        addMipmap(0, 18, std::byte{ 0x11 });

        auto result = BlpParser::parse(m_data);

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value().format(),
            TextureFormat::Indexed8
        );

        EXPECT_EQ(result.value().dataSize(), 18u);
    }

    TEST_F(BlpTextureTests, ParsesRectangularMipChain)
    {
        createHeader(8, 4, 2, 8, 7);

        addMipmap(0, 32, std::byte{ 0x11 });
        addMipmap(1, 16, std::byte{ 0x22 });
        addMipmap(2, 16, std::byte{ 0x33 });
        addMipmap(3, 16, std::byte{ 0x44 });

        auto result = BlpParser::parse(m_data);

        ASSERT_TRUE(result);

        const auto mipmaps = result.value().mipmaps();

        ASSERT_EQ(mipmaps.size(), 4u);

        EXPECT_EQ(mipmaps[0].width, 8u);
        EXPECT_EQ(mipmaps[0].height, 4u);

        EXPECT_EQ(mipmaps[1].width, 4u);
        EXPECT_EQ(mipmaps[1].height, 2u);

        EXPECT_EQ(mipmaps[2].width, 2u);
        EXPECT_EQ(mipmaps[2].height, 1u);

        EXPECT_EQ(mipmaps[3].width, 1u);
        EXPECT_EQ(mipmaps[3].height, 1u);
    }

    TEST_F(BlpTextureTests, ParsesNonPowerOfTwoBC3)
    {
        createHeader(5, 7, 2, 8, 7);

        // ceil(5 / 4) * ceil(7 / 4) * 16 = 64.
        addMipmap(0, 64, std::byte{ 0x11 });

        auto result = BlpParser::parse(m_data);

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value().width(), 5u);
        EXPECT_EQ(result.value().height(), 7u);
        EXPECT_EQ(result.value().dataSize(), 64u);
    }

    TEST_F(BlpTextureTests, AcceptsIncompleteMipChain)
    {
        createHeader(8, 8, 2, 8, 7);

        addMipmap(0, 64, std::byte{ 0x11 });
        addMipmap(1, 16, std::byte{ 0x22 });

        auto result = BlpParser::parse(m_data);

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value().mipmapCount(), 2u);
        EXPECT_EQ(result.value().dataSize(), 80u);
    }

    TEST_F(BlpTextureTests, AcceptsTextureWithoutMipmaps)
    {
        createHeader(8, 8, 2, 8, 7, 0);

        addMipmap(0, 64, std::byte{ 0x11 });

        auto result = BlpParser::parse(m_data);

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value().mipmapCount(), 1u);
        EXPECT_EQ(result.value().header().hasMipmaps, 0u);
    }

    TEST_F(BlpTextureTests, AcceptsPaddingBetweenMipmaps)
    {
        createHeader(8, 8, 2, 8, 7);

        addMipmap(0, 64, std::byte{ 0x11 }, 12);
        addMipmap(1, 16, std::byte{ 0x22 }, 20);

        auto result = BlpParser::parse(m_data);

        ASSERT_TRUE(result);

        const auto& texture = result.value();

        EXPECT_EQ(texture.dataSize(), 80u);
        EXPECT_EQ(texture.mipmaps()[1].offset, 64u);

        auto mipmap = texture.mipmapData(1);

        ASSERT_TRUE(mipmap);

        EXPECT_EQ(
            mipmap.value().front(),
            std::byte{ 0x22 }
        );
    }

    TEST_F(BlpTextureTests, AcceptsUnorderedPhysicalPayloads)
    {
        createHeader(8, 8, 2, 8, 7);

        // Write level 1 before level 0.
        addMipmap(1, 16, std::byte{ 0x22 });
        addMipmap(0, 64, std::byte{ 0x11 });

        auto result = BlpParser::parse(m_data);

        ASSERT_TRUE(result);

        const auto& texture = result.value();

        EXPECT_EQ(texture.dataSize(), 80u);

        EXPECT_EQ(
            texture.header().mipmapOffsets[0],
            1188u
        );

        EXPECT_EQ(
            texture.header().mipmapOffsets[1],
            1172u
        );

        auto mip0 = texture.mipmapData(0);
        auto mip1 = texture.mipmapData(1);

        ASSERT_TRUE(mip0);
        ASSERT_TRUE(mip1);

        EXPECT_EQ(mip0.value().front(), std::byte{ 0x11 });
        EXPECT_EQ(mip1.value().front(), std::byte{ 0x22 });

        EXPECT_EQ(texture.mipmaps()[0].offset, 0u);
        EXPECT_EQ(texture.mipmaps()[1].offset, 64u);
    }

    TEST_F(BlpTextureTests, AcceptsTrailingBytes)
    {
        m_data.resize(
            m_data.size() + 32,
            std::byte{ 0xFF }
        );

        auto result = BlpParser::parse(m_data);

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value().dataSize(), 112u);
    }

    TEST_F(BlpTextureTests, RejectsInvalidHeader)
    {
        writeUint8(0, 0);

        auto result = BlpParser::parse(m_data);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            ErrorCode::InvalidMagic
        );
    }

    TEST_F(BlpTextureTests, RejectsUnsupportedAlphaEncoding)
    {
        writeUint8(10, 255);

        auto result = BlpParser::parse(m_data);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            ErrorCode::UnsupportedFormat
        );
    }

    TEST_F(BlpTextureTests, RejectsUnsupportedAlphaDepth)
    {
        writeUint8(9, 3);

        auto result = BlpParser::parse(m_data);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            ErrorCode::UnsupportedFormat
        );
    }

    TEST_F(BlpTextureTests, RejectsMissingPayloads)
    {
        createHeader(8, 8, 2, 8, 7);

        auto result = BlpParser::parse(m_data);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            ErrorCode::InvalidData
        );
    }

    TEST_F(BlpTextureTests, RejectsMissingBaseMipmap)
    {
        createHeader(8, 8, 2, 8, 7);

        addMipmap(1, 16, std::byte{ 0x22 });

        auto result = BlpParser::parse(m_data);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            ErrorCode::InvalidData
        );
    }

    TEST_F(BlpTextureTests, RejectsMissingIntermediateLevel)
    {
        createHeader(8, 8, 2, 8, 7);

        addMipmap(0, 64, std::byte{ 0x11 });
        addMipmap(2, 16, std::byte{ 0x33 });

        auto result = BlpParser::parse(m_data);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            ErrorCode::InvalidData
        );
    }

    TEST_F(BlpTextureTests, RejectsTooManyMipmaps)
    {
        createHeader(1, 1, 2, 8, 7);

        addMipmap(0, 16, std::byte{ 0x11 });
        addMipmap(1, 16, std::byte{ 0x22 });

        auto result = BlpParser::parse(m_data);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            ErrorCode::InvalidData
        );
    }

    TEST_F(BlpTextureTests, RejectsZeroOffsetWithNonzeroSize)
    {
        writeUint32(20, 0);

        auto result = BlpParser::parse(m_data);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            ErrorCode::InvalidData
        );
    }

    TEST_F(BlpTextureTests, RejectsNonzeroOffsetWithZeroSize)
    {
        writeUint32(84, 0);

        auto result = BlpParser::parse(m_data);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            ErrorCode::InvalidData
        );
    }

    TEST_F(BlpTextureTests, RejectsPayloadInsideHeader)
    {
        writeUint32(20, 100);

        auto result = BlpParser::parse(m_data);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            ErrorCode::InvalidData
        );
    }

    TEST_F(BlpTextureTests, RejectsPayloadBeyondFile)
    {
        writeUint32(
            20,
            static_cast<std::uint32_t>(m_data.size())
        );

        auto result = BlpParser::parse(m_data);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            ErrorCode::OutOfBounds
        );
    }

    TEST_F(BlpTextureTests, RejectsTruncatedPayload)
    {
        m_data.pop_back();

        auto result = BlpParser::parse(m_data);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            ErrorCode::OutOfBounds
        );
    }

    TEST_F(BlpTextureTests, RejectsIncorrectPayloadSize)
    {
        // Base mipmap should contain 64 bytes.
        writeUint32(84, 63);

        auto result = BlpParser::parse(m_data);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            ErrorCode::InvalidData
        );

        ASSERT_TRUE(result.error().offset.has_value());
        EXPECT_EQ(*result.error().offset, 84u);
    }

    TEST_F(BlpTextureTests, RejectsOverlappingMipmaps)
    {
        // Move level 1 into level 0's payload.
        writeUint32(24, 1180);

        auto result = BlpParser::parse(m_data);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            ErrorCode::InvalidData
        );

        ASSERT_TRUE(result.error().offset.has_value());
        EXPECT_EQ(*result.error().offset, 24u);
    }

    TEST_F(BlpTextureTests, RejectsExtremePayloadOffset)
    {
        writeUint32(
            20,
            std::numeric_limits<std::uint32_t>::max()
        );

        auto result = BlpParser::parse(m_data);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            ErrorCode::OutOfBounds
        );
    }

    TEST_F(BlpTextureTests, RejectsUnrepresentableBC3Size)
    {
        constexpr auto maxDimension =
            std::numeric_limits<std::uint32_t>::max();

        createHeader(maxDimension, maxDimension, 2, 8, 7);

        addMipmap(0, 16, std::byte{ 0x11 });

        auto result = BlpParser::parse(m_data);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            ErrorCode::InvalidData
        );
    }

    TEST_F(BlpTextureTests, RejectsUnrepresentableBGRASize)
    {
        constexpr auto maxDimension =
            std::numeric_limits<std::uint32_t>::max();

        createHeader(maxDimension, maxDimension, 3, 8, 0);

        addMipmap(0, 4, std::byte{ 0x11 });

        auto result = BlpParser::parse(m_data);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            ErrorCode::InvalidData
        );
    }

    TEST_F(BlpTextureTests, RejectsUnrepresentableIndexedSize)
    {
        constexpr auto maxDimension =
            std::numeric_limits<std::uint32_t>::max();

        createHeader(maxDimension, 1, 1, 8, 0);

        addMipmap(0, 1, std::byte{ 0x11 });

        auto result = BlpParser::parse(m_data);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            ErrorCode::InvalidData
        );
    }
    TEST_F(BlpTextureTests, OwnedOrderedReusesBuffer)
    {
        const auto* address = m_data.data();
        auto result = BlpParser::parseOwned(std::move(m_data));
        ASSERT_TRUE(result);
        EXPECT_EQ(result.value().data().data(), address);
        EXPECT_EQ(result.value().dataSize(), 112u);
        EXPECT_EQ(result.value().mipmapData(2).value().front(), std::byte{0x33});
    }

    TEST_F(BlpTextureTests, OwnedUnorderedMatchesBorrowed)
    {
        createHeader(8, 8, 2, 8, 7);
        addMipmap(1, 16, std::byte{0x22});
        addMipmap(0, 64, std::byte{0x11});
        auto borrowed = BlpParser::parse(m_data);
        auto owned = BlpParser::parseOwned(std::move(m_data));
        ASSERT_TRUE(borrowed);
        ASSERT_TRUE(owned);
        EXPECT_TRUE(std::ranges::equal(borrowed.value().data(), owned.value().data()));
    }

    TEST_F(BlpTextureTests, OwnedInvalidMatchesBorrowedError)
    {
        m_data.resize(10);
        auto borrowed = BlpParser::parse(m_data);
        auto owned = BlpParser::parseOwned(std::move(m_data));
        ASSERT_FALSE(borrowed);
        ASSERT_FALSE(owned);
        EXPECT_EQ(borrowed.error().code, owned.error().code);
        EXPECT_EQ(borrowed.error().offset, owned.error().offset);
    }

    TEST_F(BlpTextureTests, ClassifiesFlagsWithoutPayload)
    {
        BlpHeader header{};
        header.type = BlpContentType::Direct;
        header.encoding = BlpEncoding::Dxt;
        header.alphaDepth = 8;
        header.alphaEncoding = 7;
        auto result = BlpParser::classifyFormat(header);
        ASSERT_TRUE(result);
        EXPECT_EQ(result.value(), TextureFormat::BC3);
        header.alphaDepth = 4;
        EXPECT_FALSE(BlpParser::classifyFormat(header));
        header.alphaDepth = 8;
        header.type = BlpContentType::Jpeg;
        EXPECT_FALSE(BlpParser::classifyFormat(header));
    }

    template<class T> concept TemporaryBlpData = requires(T&& t) { std::move(t).data(); };
    template<class T> concept TemporaryBlpHeader = requires(T&& t) { std::move(t).header(); };
    template<class T> concept TemporaryBlpMips = requires(T&& t) { std::move(t).mipmaps(); };
    template<class T> concept TemporaryBlpMipData = requires(T&& t) { std::move(t).mipmapData(0); };
    static_assert(!TemporaryBlpData<BlpTexture>);
    static_assert(!TemporaryBlpHeader<BlpTexture>);
    static_assert(!TemporaryBlpMips<BlpTexture>);
    static_assert(!TemporaryBlpMipData<BlpTexture>);
}