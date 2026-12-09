#include <gtest/gtest.h>

#include <wow/io/BinaryReader.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <span>
#include <type_traits>
#include <vector>

namespace wow::io
{
    static_assert(std::is_copy_constructible_v<BinaryReader>);
    static_assert(std::is_copy_assignable_v<BinaryReader>);
    static_assert(std::is_move_constructible_v<BinaryReader>);
    static_assert(std::is_move_assignable_v<BinaryReader>);

    // Vector construction
    static_assert(std::is_constructible_v<
        BinaryReader, std::vector<std::byte>&>);
    static_assert(std::is_constructible_v<
        BinaryReader, const std::vector<std::byte>&>);
    static_assert(!std::is_constructible_v<
        BinaryReader, std::vector<std::byte>>);
    static_assert(!std::is_constructible_v<
        BinaryReader, const std::vector<std::byte>>);

    // Array construction
    static_assert(std::is_constructible_v<
        BinaryReader, std::array<std::byte, 8>&>);
    static_assert(std::is_constructible_v<
        BinaryReader, const std::array<std::byte, 8>&>);
    static_assert(!std::is_constructible_v<
        BinaryReader, std::array<std::byte, 8>>);
    static_assert(!std::is_constructible_v<
        BinaryReader, const std::array<std::byte, 8>>);

    // Span construction
    static_assert(std::is_constructible_v<
        BinaryReader, std::span<const std::byte>&>);
    static_assert(std::is_constructible_v<
        BinaryReader, std::span<const std::byte>>);
    static_assert(std::is_constructible_v<
        BinaryReader, std::span<std::byte>>);

    class BinaryReaderTests : public ::testing::Test
    {
    protected:

        const std::array<std::byte, 8> m_data{
            std::byte{0x78},
            std::byte{0x56},
            std::byte{0x34},
            std::byte{0x12},
            std::byte{0xEF},
            std::byte{0xCD},
            std::byte{0xAB},
            std::byte{0x90}
        };

        BinaryReader m_reader{ m_data };
    };

    TEST_F(BinaryReaderTests, InitialStateIsCorrect)
    {
        EXPECT_EQ(m_reader.position(), 0u);
        EXPECT_EQ(m_reader.size(), 8u);
        EXPECT_EQ(m_reader.remaining(), 8u);
        EXPECT_FALSE(m_reader.eof());
    }

    TEST_F(BinaryReaderTests, ReadsUint8)
    {
        auto result = m_reader.read<std::uint8_t>();

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value(), 0x78u);
        EXPECT_EQ(m_reader.position(), 1u);
    }

    TEST_F(BinaryReaderTests, ReadsUint16LittleEndian)
    {
        auto result = m_reader.read<std::uint16_t>();

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value(), 0x5678u);
        EXPECT_EQ(m_reader.position(), 2u);
    }

    TEST_F(BinaryReaderTests, ReadsUint32LittleEndian)
    {
        auto result = m_reader.read<std::uint32_t>();

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value(), 0x12345678u);
        EXPECT_EQ(m_reader.position(), 4u);
    }

    TEST_F(BinaryReaderTests, ReadsUint64LittleEndian)
    {
        auto result = m_reader.read<std::uint64_t>();

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value(),
            0x90ABCDEF12345678ULL
        );

        EXPECT_EQ(m_reader.position(), 8u);
        EXPECT_TRUE(m_reader.eof());
    }

    TEST_F(BinaryReaderTests, SequentialReadsAdvanceCursor)
    {
        auto first = m_reader.read<std::uint32_t>();
        auto second = m_reader.read<std::uint32_t>();

        ASSERT_TRUE(first);
        ASSERT_TRUE(second);

        EXPECT_EQ(first.value(), 0x12345678u);
        EXPECT_EQ(second.value(), 0x90ABCDEFu);

        EXPECT_EQ(m_reader.position(), 8u);
        EXPECT_EQ(m_reader.remaining(), 0u);
        EXPECT_TRUE(m_reader.eof());
    }

    TEST_F(BinaryReaderTests, RandomAccessPreservesCursor)
    {
        ASSERT_TRUE(m_reader.seek(2));

        auto result =
            m_reader.readAt<std::uint32_t>(4);

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value(), 0x90ABCDEFu);
        EXPECT_EQ(m_reader.position(), 2u);
    }

    TEST_F(BinaryReaderTests, SupportsUnalignedReads)
    {
        auto result =
            m_reader.readAt<std::uint32_t>(1);

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value(), 0xEF123456u);
    }

    TEST_F(BinaryReaderTests, ReadsSignedInteger)
    {
        const std::array<std::byte, 2> data{
            std::byte{0xFE},
            std::byte{0xFF}
        };

        BinaryReader reader(data);

        auto result = reader.read<std::int16_t>();

        ASSERT_TRUE(result);
        EXPECT_EQ(result.value(), -2);
    }

    TEST_F(BinaryReaderTests, ReadsFloat)
    {
        // IEEE 754 representation of 1.5f
        const std::array<std::byte, 4> data{
            std::byte{0x00},
            std::byte{0x00},
            std::byte{0xC0},
            std::byte{0x3F}
        };

        BinaryReader reader(data);

        auto result = reader.read<float>();

        ASSERT_TRUE(result);
        EXPECT_FLOAT_EQ(result.value(), 1.5f);
    }

    TEST_F(BinaryReaderTests, ReadsDouble)
    {
        // IEEE 754 representation of 1.5
        const std::array<std::byte, 8> data{
            std::byte{0x00},
            std::byte{0x00},
            std::byte{0x00},
            std::byte{0x00},
            std::byte{0x00},
            std::byte{0x00},
            std::byte{0xF8},
            std::byte{0x3F}
        };

        BinaryReader reader(data);

        auto result = reader.read<double>();

        ASSERT_TRUE(result);
        EXPECT_DOUBLE_EQ(result.value(), 1.5);
    }

    TEST_F(BinaryReaderTests, ReadsByteRangeWithoutCopying)
    {
        auto result = m_reader.readBytes(4);

        ASSERT_TRUE(result);

        const auto bytes = result.value();

        EXPECT_EQ(bytes.size(), 4u);
        EXPECT_EQ(bytes.data(), m_data.data());
        EXPECT_EQ(m_reader.position(), 4u);
    }

    TEST_F(BinaryReaderTests, RandomAccessBytesPreserveCursor)
    {
        auto result = m_reader.readBytesAt(2, 3);

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value().size(), 3u);

        EXPECT_EQ(
            result.value().data(),
            m_data.data() + 2
        );

        EXPECT_EQ(m_reader.position(), 0u);
    }

    TEST_F(BinaryReaderTests, SeekChangesPosition)
    {
        ASSERT_TRUE(m_reader.seek(4));

        EXPECT_EQ(m_reader.position(), 4u);
        EXPECT_EQ(m_reader.remaining(), 4u);
    }

    TEST_F(BinaryReaderTests, SkipAdvancesPosition)
    {
        ASSERT_TRUE(m_reader.seek(2));
        ASSERT_TRUE(m_reader.skip(3));

        EXPECT_EQ(m_reader.position(), 5u);
        EXPECT_EQ(m_reader.remaining(), 3u);
    }

    TEST_F(BinaryReaderTests, CanSeekToEnd)
    {
        ASSERT_TRUE(m_reader.seek(8));

        EXPECT_TRUE(m_reader.eof());
        EXPECT_EQ(m_reader.remaining(), 0u);
    }

    TEST_F(BinaryReaderTests, CanSeekBackwards)
    {
        ASSERT_TRUE(m_reader.seek(6));
        ASSERT_TRUE(m_reader.seek(2));

        EXPECT_EQ(m_reader.position(), 2u);
    }

    TEST_F(BinaryReaderTests, FailedReadPreservesCursor)
    {
        ASSERT_TRUE(m_reader.seek(6));

        auto result = m_reader.read<std::uint32_t>();

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::OutOfBounds
        );

        ASSERT_TRUE(result.error().offset.has_value());
        EXPECT_EQ(*result.error().offset, 6u);

        EXPECT_EQ(m_reader.position(), 6u);
    }

    TEST_F(BinaryReaderTests, FailedByteReadPreservesCursor)
    {
        ASSERT_TRUE(m_reader.seek(6));

        auto result = m_reader.readBytes(3);

        EXPECT_FALSE(result);
        EXPECT_EQ(m_reader.position(), 6u);
    }

    TEST_F(BinaryReaderTests, FailedSeekPreservesCursor)
    {
        ASSERT_TRUE(m_reader.seek(3));

        auto result = m_reader.seek(9);

        EXPECT_FALSE(result);
        EXPECT_EQ(m_reader.position(), 3u);
    }

    TEST_F(BinaryReaderTests, FailedSkipPreservesCursor)
    {
        ASSERT_TRUE(m_reader.seek(3));

        auto result = m_reader.skip(6);

        EXPECT_FALSE(result);
        EXPECT_EQ(m_reader.position(), 3u);
    }

    TEST_F(BinaryReaderTests, RejectsOverflowingOffset)
    {
        const auto offset =
            (std::numeric_limits<std::size_t>::max)();

        auto result =
            m_reader.readAt<std::uint32_t>(offset);

        EXPECT_FALSE(result);
        EXPECT_EQ(m_reader.position(), 0u);
    }

    TEST_F(BinaryReaderTests, RejectsOverflowingByteCount)
    {
        const auto count =
            (std::numeric_limits<std::size_t>::max)();

        auto result = m_reader.readBytesAt(1, count);

        EXPECT_FALSE(result);
        EXPECT_EQ(m_reader.position(), 0u);
    }

    TEST_F(BinaryReaderTests, SubReaderHasIndependentCursor)
    {
        ASSERT_TRUE(m_reader.seek(1));

        auto result = m_reader.subReader(4, 4);

        ASSERT_TRUE(result);

        auto child = result.value();

        EXPECT_EQ(child.size(), 4u);
        EXPECT_EQ(child.position(), 0u);

        auto value = child.read<std::uint32_t>();

        ASSERT_TRUE(value);

        EXPECT_EQ(value.value(), 0x90ABCDEFu);
        EXPECT_TRUE(child.eof());

        EXPECT_EQ(m_reader.position(), 1u);
    }

    TEST_F(BinaryReaderTests, SubReaderEnforcesItsOwnBounds)
    {
        auto result = m_reader.subReader(2, 2);

        ASSERT_TRUE(result);

        auto child = result.value();

        auto invalid = child.read<std::uint32_t>();

        EXPECT_FALSE(invalid);
        EXPECT_EQ(child.position(), 0u);
    }

    TEST_F(BinaryReaderTests, RejectsInvalidSubReader)
    {
        auto result = m_reader.subReader(6, 4);

        EXPECT_FALSE(result);
    }

    TEST_F(BinaryReaderTests, ZeroLengthReadAtEndSucceeds)
    {
        ASSERT_TRUE(m_reader.seek(8));

        auto result = m_reader.readBytes(0);

        ASSERT_TRUE(result);

        EXPECT_TRUE(result.value().empty());
        EXPECT_TRUE(m_reader.eof());
    }

    TEST_F(BinaryReaderTests, EmptyReaderIsValid)
    {
        BinaryReader reader{
            std::span<const std::byte>{}
        };

        EXPECT_EQ(reader.size(), 0u);
        EXPECT_EQ(reader.position(), 0u);
        EXPECT_EQ(reader.remaining(), 0u);
        EXPECT_TRUE(reader.eof());

        EXPECT_TRUE(reader.seek(0));
        EXPECT_TRUE(reader.skip(0));
        EXPECT_TRUE(reader.readBytes(0));

        EXPECT_FALSE(reader.read<std::uint8_t>());
    }

    TEST_F(BinaryReaderTests, CopyPreservesIndependentCursor)
    {
        ASSERT_TRUE(m_reader.seek(2));

        auto copy = m_reader;

        EXPECT_EQ(copy.position(), 2u);
        EXPECT_EQ(copy.size(), m_reader.size());
        EXPECT_EQ(copy.remaining(), m_reader.remaining());

        const auto copiedValue = copy.read<std::uint16_t>();

        ASSERT_TRUE(copiedValue);

        EXPECT_EQ(copiedValue.value(), 0x1234u);
        EXPECT_EQ(copy.position(), 4u);
        EXPECT_EQ(m_reader.position(), 2u);

        const auto originalValue = m_reader.read<std::uint8_t>();

        ASSERT_TRUE(originalValue);

        EXPECT_EQ(originalValue.value(), 0x34u);
        EXPECT_EQ(m_reader.position(), 3u);
        EXPECT_EQ(copy.position(), 4u);
    }

    TEST_F(BinaryReaderTests, SubReaderOutlivesParentReader)
    {
        const auto result =
            [&]()
            {
                BinaryReader parent{ m_data };

                return parent.subReader(4, 4);
            }();

        ASSERT_TRUE(result);

        auto child = result.value();

        EXPECT_EQ(child.position(), 0u);
        EXPECT_EQ(child.size(), 4u);

        const auto value = child.read<std::uint32_t>();

        ASSERT_TRUE(value);

        EXPECT_EQ(value.value(), 0x90ABCDEFu);
        EXPECT_TRUE(child.eof());
    }

    static_assert(!std::is_constructible_v<BinaryReader, std::vector<std::byte>, std::size_t>);
    static_assert(!std::is_constructible_v<BinaryReader, const std::array<std::byte, 8>, std::size_t>);
    static_assert(std::is_constructible_v<BinaryReader, std::span<const std::byte>, std::size_t>);

    TEST_F(BinaryReaderTests, NonzeroOriginPreservesRelativeCursor)
    {
        const std::array<std::byte, 8> data{};
        BinaryReader reader{data, 100};
        EXPECT_EQ(reader.baseOffset(), 100u);
        ASSERT_TRUE(reader.seek(3));
        EXPECT_EQ(reader.position(), 3u);
        EXPECT_EQ(reader.absolutePosition(), 103u);
        ASSERT_TRUE(reader.readAt<std::uint16_t>(0));
        EXPECT_EQ(reader.position(), 3u);
        ASSERT_TRUE(reader.read<std::uint16_t>());
        EXPECT_EQ(reader.absolutePosition(), 105u);
        EXPECT_EQ(reader.remaining(), 3u);
    }

    TEST_F(BinaryReaderTests, FailedOperationsReportAbsoluteOffsets)
    {
        const std::array<std::byte, 8> data{};
        BinaryReader reader{data, 100};
        ASSERT_TRUE(reader.seek(7));
        const auto primitive = reader.read<std::uint16_t>();
        const auto bytes = reader.readBytes(2);
        const auto at = reader.readAt<std::uint32_t>(6);
        const auto bytesAt = reader.readBytesAt(9, 1);
        const auto seek = reader.seek(10);
        const auto skip = reader.skip(2);
        const auto sub = reader.subReader(6, 3);
        ASSERT_FALSE(primitive); ASSERT_FALSE(bytes); ASSERT_FALSE(at);
        ASSERT_FALSE(bytesAt); ASSERT_FALSE(seek); ASSERT_FALSE(skip); ASSERT_FALSE(sub);
        EXPECT_EQ(primitive.error().offset, 107u);
        EXPECT_EQ(bytes.error().offset, 107u);
        EXPECT_EQ(at.error().offset, 106u);
        EXPECT_EQ(bytesAt.error().offset, 109u);
        EXPECT_EQ(seek.error().offset, 110u);
        EXPECT_EQ(skip.error().offset, 107u);
        EXPECT_EQ(sub.error().offset, 106u);
        EXPECT_EQ(reader.position(), 7u);
    }

    TEST_F(BinaryReaderTests, NestedSubreadersAccumulateOriginOnce)
    {
        const std::array<std::byte, 16> data{};
        BinaryReader parent{data, 100};
        ASSERT_TRUE(parent.seek(9));
        auto child = parent.subReader(4, 8);
        ASSERT_TRUE(child);
        auto grandchild = child.value().subReader(2, 3);
        ASSERT_TRUE(grandchild);
        EXPECT_EQ(grandchild.value().baseOffset(), 106u);
        ASSERT_TRUE(grandchild.value().skip(2));
        const auto failure = grandchild.value().read<std::uint16_t>();
        ASSERT_FALSE(failure);
        EXPECT_EQ(failure.error().offset, 108u);
        EXPECT_EQ(parent.position(), 9u);
        EXPECT_EQ(child.value().position(), 0u);
    }

    TEST_F(BinaryReaderTests, OverflowDoesNotPreventValidReads)
    {
        constexpr auto max = (std::numeric_limits<std::size_t>::max)();
        const std::array<std::byte, 4> data{};
        BinaryReader reader{data, max};
        EXPECT_EQ(reader.absolutePosition(), max);
        ASSERT_TRUE(reader.read<std::uint8_t>());
        EXPECT_FALSE(reader.absolutePosition());
        auto child = reader.subReader(1, 2);
        ASSERT_TRUE(child);
        EXPECT_FALSE(child.value().baseOffset());
        ASSERT_TRUE(child.value().read<std::uint16_t>());
        const auto failure = child.value().read<std::uint8_t>();
        ASSERT_FALSE(failure);
        EXPECT_FALSE(failure.error().offset);
        ASSERT_TRUE(reader.seek(0));
        EXPECT_EQ(reader.absolutePosition(), max);
    }

}