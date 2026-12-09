#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <span>
#include <type_traits>
#include <vector>

#include "wow/core/Error.h"
#include "wow/io/ChunkReader.h"

using wow::core::ErrorCode;
using wow::io::ChunkReader;
using wow::io::FourCC;

namespace
{
    void appendUint32(
        std::vector<std::byte>& data,
        std::uint32_t value)
    {
        for (unsigned int shift = 0;
            shift < 32;
            shift += 8)
        {
            data.push_back(
                static_cast<std::byte>(
                    (value >> shift) & 0xFFu));
        }
    }

    void appendChunk(
        std::vector<std::byte>& data,
        FourCC id,
        std::initializer_list<std::uint8_t> payload)
    {
        appendUint32(data, id.value());

        appendUint32(
            data,
            static_cast<std::uint32_t>(payload.size()));

        for (const auto value : payload)
        {
            data.push_back(
                static_cast<std::byte>(value));
        }
    }
}

namespace wow::io
{
    static_assert(std::is_copy_constructible_v<ChunkReader>);
    static_assert(std::is_copy_assignable_v<ChunkReader>);
    static_assert(std::is_move_constructible_v<ChunkReader>);
    static_assert(std::is_move_assignable_v<ChunkReader>);

    // Vector construction
    static_assert(std::is_constructible_v<
        ChunkReader, std::vector<std::byte>&>);
    static_assert(std::is_constructible_v<
        ChunkReader, const std::vector<std::byte>&>);
    static_assert(!std::is_constructible_v<
        ChunkReader, std::vector<std::byte>>);
    static_assert(!std::is_constructible_v<
        ChunkReader, const std::vector<std::byte>>);

    // Array construction
    static_assert(std::is_constructible_v<
        ChunkReader, std::array<std::byte, 8>&>);
    static_assert(std::is_constructible_v<
        ChunkReader, const std::array<std::byte, 8>&>);
    static_assert(!std::is_constructible_v<
        ChunkReader, std::array<std::byte, 8>>);
    static_assert(!std::is_constructible_v<
        ChunkReader, const std::array<std::byte, 8>>);

    // Span construction
    static_assert(std::is_constructible_v<
        ChunkReader, std::span<const std::byte>&>);
    static_assert(std::is_constructible_v<
        ChunkReader, std::span<const std::byte>>);
    static_assert(std::is_constructible_v<
        ChunkReader, std::span<std::byte>>);

    TEST(ChunkReaderTests, EmptyInputIsAtEof)
    {
        const ChunkReader reader{
            std::span<const std::byte>{}
        };

        EXPECT_TRUE(reader.eof());
        EXPECT_EQ(reader.position(), 0u);
        EXPECT_EQ(reader.size(), 0u);
        EXPECT_EQ(reader.remaining(), 0u);
    }

    TEST(ChunkReaderTests, ReadsSingleChunk)
    {
        std::vector<std::byte> data;

        appendChunk(data, FourCC{ "TEST" }, { 1, 2, 3, 4 });

        ChunkReader reader{ data };

        const auto result = reader.readNext();

        ASSERT_TRUE(result);

        const auto& chunk = result.value();

        EXPECT_EQ(chunk.id, FourCC{ "TEST" });
        EXPECT_EQ(chunk.size, 4u);
        EXPECT_EQ(chunk.headerOffset, 0u);
        EXPECT_EQ(chunk.payloadOffset, 8u);

        ASSERT_EQ(chunk.payload.size(), 4u);

        EXPECT_EQ(chunk.payload[0], std::byte{ 1 });
        EXPECT_EQ(chunk.payload[1], std::byte{ 2 });
        EXPECT_EQ(chunk.payload[2], std::byte{ 3 });
        EXPECT_EQ(chunk.payload[3], std::byte{ 4 });

        EXPECT_EQ(reader.position(), 12u);
        EXPECT_TRUE(reader.eof());
    }

    TEST(ChunkReaderTests, ReadsMultipleChunks)
    {
        std::vector<std::byte> data;

        appendChunk(data, FourCC{ "MD21" }, { 1, 2, 3, 4 });
        appendChunk(data, FourCC{ "SFID" }, { 5, 6 });
        appendChunk(data, FourCC{ "TXID" }, { 7 });

        ChunkReader reader{ data };

        const auto first = reader.readNext();

        ASSERT_TRUE(first);
        EXPECT_EQ(first.value().id, FourCC{ "MD21" });
        EXPECT_EQ(reader.position(), 12u);

        const auto second = reader.readNext();

        ASSERT_TRUE(second);
        EXPECT_EQ(second.value().id, FourCC{ "SFID" });
        EXPECT_EQ(second.value().headerOffset, 12u);
        EXPECT_EQ(second.value().payloadOffset, 20u);
        EXPECT_EQ(reader.position(), 22u);

        const auto third = reader.readNext();

        ASSERT_TRUE(third);
        EXPECT_EQ(third.value().id, FourCC{ "TXID" });
        EXPECT_EQ(third.value().headerOffset, 22u);
        EXPECT_EQ(third.value().payloadOffset, 30u);

        EXPECT_EQ(reader.position(), 31u);
        EXPECT_TRUE(reader.eof());
    }

    TEST(ChunkReaderTests, ReportsRemainingBytes)
    {
        std::vector<std::byte> data;

        appendChunk(data, FourCC{ "ONE1" }, { 1, 2 });
        appendChunk(data, FourCC{ "TWO2" }, { 3, 4 });

        ChunkReader reader{ data };

        EXPECT_EQ(reader.size(), 20u);
        EXPECT_EQ(reader.remaining(), 20u);

        ASSERT_TRUE(reader.readNext());

        EXPECT_EQ(reader.remaining(), 10u);

        ASSERT_TRUE(reader.readNext());

        EXPECT_EQ(reader.remaining(), 0u);
    }

    TEST(ChunkReaderTests, SupportsEmptyPayload)
    {
        std::vector<std::byte> data;

        appendChunk(data, FourCC{ "ZERO" }, {});

        ChunkReader reader{ data };

        const auto result = reader.readNext();

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value().size, 0u);
        EXPECT_TRUE(result.value().payload.empty());
        EXPECT_EQ(reader.position(), 8u);
        EXPECT_TRUE(reader.eof());
    }

    TEST(ChunkReaderTests, SupportsConsecutiveEmptyChunks)
    {
        std::vector<std::byte> data;

        appendChunk(data, FourCC{ "ONE1" }, {});
        appendChunk(data, FourCC{ "TWO2" }, {});

        ChunkReader reader{ data };

        ASSERT_TRUE(reader.readNext());
        EXPECT_EQ(reader.position(), 8u);

        ASSERT_TRUE(reader.readNext());
        EXPECT_EQ(reader.position(), 16u);

        EXPECT_TRUE(reader.eof());
    }

    TEST(ChunkReaderTests, PeekDoesNotAdvanceCursor)
    {
        std::vector<std::byte> data;

        appendChunk(data, FourCC{ "TEST" }, { 1, 2, 3 });

        ChunkReader reader{ data };

        const auto result = reader.peekNext();

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value().id, FourCC{ "TEST" });
        EXPECT_EQ(reader.position(), 0u);
        EXPECT_EQ(reader.remaining(), 11u);
        EXPECT_FALSE(reader.eof());
    }

    TEST(ChunkReaderTests, PeekAndReadReturnSameChunk)
    {
        std::vector<std::byte> data;

        appendChunk(data, FourCC{ "TEST" }, { 1, 2, 3 });

        ChunkReader reader{ data };

        const auto peeked = reader.peekNext();
        const auto consumed = reader.readNext();

        ASSERT_TRUE(peeked);
        ASSERT_TRUE(consumed);

        EXPECT_EQ(peeked.value().id, consumed.value().id);
        EXPECT_EQ(peeked.value().size, consumed.value().size);

        EXPECT_EQ(
            peeked.value().payload.data(),
            consumed.value().payload.data());

        EXPECT_TRUE(reader.eof());
    }

    TEST(ChunkReaderTests, ResetReturnsToBeginning)
    {
        std::vector<std::byte> data;

        appendChunk(data, FourCC{ "TEST" }, { 1 });

        ChunkReader reader{ data };

        ASSERT_TRUE(reader.readNext());
        ASSERT_TRUE(reader.eof());

        reader.reset();

        EXPECT_EQ(reader.position(), 0u);
        EXPECT_EQ(reader.remaining(), data.size());
        EXPECT_FALSE(reader.eof());

        const auto result = reader.readNext();

        ASSERT_TRUE(result);
        EXPECT_EQ(result.value().id, FourCC{ "TEST" });
    }

    TEST(ChunkReaderTests, PayloadReferencesOriginalData)
    {
        std::vector<std::byte> data;

        appendChunk(data, FourCC{ "TEST" }, { 1, 2, 3, 4 });

        ChunkReader reader{ data };

        const auto result = reader.readNext();

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value().payload.data(),
            data.data() + 8);
    }

    TEST(ChunkReaderTests, CreatesPayloadScopedBinaryReader)
    {
        std::vector<std::byte> data;

        appendChunk(
            data,
            FourCC{ "TEST" },
            { 0x78, 0x56, 0x34, 0x12 });

        ChunkReader reader{ data };

        const auto result = reader.readNext();

        ASSERT_TRUE(result);

        auto payloadReader = result.value().reader();

        EXPECT_EQ(payloadReader.position(), 0u);
        EXPECT_EQ(payloadReader.size(), 4u);

        const auto value =
            payloadReader.read<std::uint32_t>();

        ASSERT_TRUE(value);

        EXPECT_EQ(value.value(), 0x12345678u);
        EXPECT_TRUE(payloadReader.eof());
    }

    TEST(ChunkReaderTests, PayloadReaderCannotAccessNextChunk)
    {
        std::vector<std::byte> data;

        appendChunk(data, FourCC{ "ONE1" }, { 1, 2 });
        appendChunk(data, FourCC{ "TWO2" }, { 3, 4 });

        ChunkReader reader{ data };

        const auto result = reader.readNext();

        ASSERT_TRUE(result);

        auto payloadReader = result.value().reader();

        const auto value =
            payloadReader.read<std::uint32_t>();

        ASSERT_FALSE(value);

        EXPECT_EQ(
            value.error().code,
            ErrorCode::OutOfBounds);
    }

    TEST(ChunkReaderTests, SupportsNestedChunks)
    {
        std::vector<std::byte> inner;

        appendChunk(inner, FourCC{ "INNR" }, { 42 });

        std::vector<std::byte> outer;

        appendUint32(outer, FourCC{ "OUTR" }.value());

        appendUint32(
            outer,
            static_cast<std::uint32_t>(inner.size()));

        outer.insert(
            outer.end(),
            inner.begin(),
            inner.end());

        ChunkReader outerReader{ outer };

        const auto outerResult = outerReader.readNext();

        ASSERT_TRUE(outerResult);

        ChunkReader innerReader{
            outerResult.value().payload
        };

        const auto innerResult = innerReader.readNext();

        ASSERT_TRUE(innerResult);

        EXPECT_EQ(innerResult.value().id, FourCC{ "INNR" });
        EXPECT_EQ(innerResult.value().headerOffset, 0u);
        EXPECT_EQ(innerResult.value().payloadOffset, 8u);

        ASSERT_EQ(innerResult.value().payload.size(), 1u);

        EXPECT_EQ(
            innerResult.value().payload[0],
            std::byte{ 42 });

        EXPECT_TRUE(innerReader.eof());
        EXPECT_TRUE(outerReader.eof());
    }

    TEST(ChunkReaderTests, RejectsReadAtEof)
    {
        ChunkReader reader{
            std::span<const std::byte>{}
        };

        const auto result = reader.readNext();

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            ErrorCode::OutOfBounds);

        EXPECT_EQ(reader.position(), 0u);
    }

    TEST(ChunkReaderTests, RejectsTruncatedHeader)
    {
        const std::vector<std::byte> data(
            7,
            std::byte{ 0 });

        ChunkReader reader{ data };

        const auto result = reader.readNext();

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            ErrorCode::OutOfBounds);

        EXPECT_EQ(reader.position(), 0u);
    }

    TEST(ChunkReaderTests, RejectsTruncatedPayload)
    {
        std::vector<std::byte> data;

        appendUint32(data, FourCC{ "TEST" }.value());
        appendUint32(data, 10u);

        data.push_back(std::byte{ 1 });
        data.push_back(std::byte{ 2 });

        ChunkReader reader{ data };

        const auto result = reader.readNext();

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            ErrorCode::OutOfBounds);

        EXPECT_EQ(reader.position(), 0u);
    }

    TEST(ChunkReaderTests, RejectsExcessivePayloadSize)
    {
        std::vector<std::byte> data;

        appendUint32(data, FourCC{ "TEST" }.value());
        appendUint32(data, 0xFFFFFFFFu);

        ChunkReader reader{ data };

        const auto result = reader.readNext();

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            ErrorCode::OutOfBounds);

        EXPECT_EQ(reader.position(), 0u);
    }

    TEST(ChunkReaderTests, FailedPeekPreservesCursor)
    {
        std::vector<std::byte> data;

        appendUint32(data, FourCC{ "TEST" }.value());
        appendUint32(data, 100u);

        ChunkReader reader{ data };

        const auto result = reader.peekNext();

        ASSERT_FALSE(result);

        EXPECT_EQ(reader.position(), 0u);
        EXPECT_EQ(reader.remaining(), 8u);
    }

    TEST(ChunkReaderTests, RejectsTrailingPartialHeader)
    {
        std::vector<std::byte> data;

        appendChunk(data, FourCC{ "TEST" }, { 1, 2 });

        data.push_back(std::byte{ 0 });
        data.push_back(std::byte{ 0 });

        ChunkReader reader{ data };

        ASSERT_TRUE(reader.readNext());

        EXPECT_EQ(reader.position(), 10u);
        EXPECT_FALSE(reader.eof());

        const auto result = reader.readNext();

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            ErrorCode::OutOfBounds);

        EXPECT_EQ(reader.position(), 10u);
    }

    TEST(ChunkReaderTests, ReportsInvalidHeaderOffset)
    {
        std::vector<std::byte> data;

        appendChunk(data, FourCC{ "TEST" }, { 1, 2 });

        data.push_back(std::byte{ 0 });

        ChunkReader reader{ data };

        ASSERT_TRUE(reader.readNext());

        const auto result = reader.readNext();

        ASSERT_FALSE(result);
        ASSERT_TRUE(result.error().offset.has_value());

        EXPECT_EQ(result.error().offset.value(), 10u);
    }

    TEST(ChunkReaderTests, ReportsInvalidPayloadOffset)
    {
        std::vector<std::byte> data;

        appendChunk(data, FourCC{ "ONE1" }, { 1, 2 });

        appendUint32(data, FourCC{ "TWO2" }.value());
        appendUint32(data, 100u);

        ChunkReader reader{ data };

        ASSERT_TRUE(reader.readNext());

        const auto result = reader.readNext();

        ASSERT_FALSE(result);
        ASSERT_TRUE(result.error().offset.has_value());

        EXPECT_EQ(result.error().offset.value(), 18u);
        EXPECT_EQ(reader.position(), 10u);
    }

    TEST(ChunkReaderTests, AcceptsUnknownChunkIdentifier)
    {
        std::vector<std::byte> data;

        appendChunk(data, FourCC{ "ZZZZ" }, { 1, 2 });

        ChunkReader reader{ data };

        const auto result = reader.readNext();

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value().id, FourCC{ "ZZZZ" });
        EXPECT_TRUE(reader.eof());
    }

    TEST(ChunkReaderTests, CopyPreservesIndependentCursor)
    {
        std::vector<std::byte> data;

        appendChunk(data, FourCC{ "ONE1" }, { 1, 2 });
        appendChunk(data, FourCC{ "TWO2" }, { 3, 4 });

        ChunkReader reader{ data };

        ASSERT_TRUE(reader.readNext());

        auto copy = reader;

        EXPECT_EQ(copy.position(), 10u);
        EXPECT_EQ(copy.size(), reader.size());
        EXPECT_EQ(copy.remaining(), reader.remaining());

        const auto copiedChunk = copy.readNext();

        ASSERT_TRUE(copiedChunk);

        EXPECT_EQ(copiedChunk.value().id, FourCC{ "TWO2" });
        EXPECT_EQ(copy.position(), 20u);
        EXPECT_TRUE(copy.eof());

        EXPECT_EQ(reader.position(), 10u);
        EXPECT_FALSE(reader.eof());

        const auto originalChunk = reader.readNext();

        ASSERT_TRUE(originalChunk);

        EXPECT_EQ(originalChunk.value().id, FourCC{ "TWO2" });
        EXPECT_EQ(reader.position(), 20u);
        EXPECT_TRUE(reader.eof());

        EXPECT_EQ(
            copiedChunk.value().payload.data(),
            originalChunk.value().payload.data());
    }

    TEST(ChunkReaderTests, ChunkViewOutlivesOriginatingReader)
    {
        std::vector<std::byte> data;

        appendChunk(data, FourCC{ "TEST" }, { 1, 2, 3, 4 });

        const auto result =
            [&]()
            {
                ChunkReader reader{ data };

                return reader.readNext();
            }();

        ASSERT_TRUE(result);

        const auto& chunk = result.value();

        EXPECT_EQ(chunk.id, FourCC{ "TEST" });
        EXPECT_EQ(chunk.size, 4u);
        EXPECT_EQ(chunk.headerOffset, 0u);
        EXPECT_EQ(chunk.payloadOffset, 8u);

        ASSERT_EQ(chunk.payload.size(), 4u);

        EXPECT_EQ(chunk.payload.data(), data.data() + 8);

        EXPECT_EQ(chunk.payload[0], std::byte{ 1 });
        EXPECT_EQ(chunk.payload[1], std::byte{ 2 });
        EXPECT_EQ(chunk.payload[2], std::byte{ 3 });
        EXPECT_EQ(chunk.payload[3], std::byte{ 4 });
    }

    TEST(ChunkReaderTests, PayloadReaderOutlivesChunkView)
    {
        std::vector<std::byte> data;

        appendChunk(
            data,
            FourCC{ "TEST" },
            { 0x78, 0x56, 0x34, 0x12 });

        ChunkReader reader{ data };

        auto payloadReader =
            BinaryReader{ std::span<const std::byte>{} };

        {
            const auto result = reader.readNext();

            ASSERT_TRUE(result);

            payloadReader = result.value().reader();
        }

        EXPECT_EQ(payloadReader.position(), 0u);
        EXPECT_EQ(payloadReader.size(), 4u);

        const auto value =
            payloadReader.read<std::uint32_t>();

        ASSERT_TRUE(value);

        EXPECT_EQ(value.value(), 0x12345678u);
        EXPECT_TRUE(payloadReader.eof());
    }
}