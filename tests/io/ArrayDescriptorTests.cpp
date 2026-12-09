#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <span>
#include <vector>

#include "wow/core/Error.h"
#include "wow/io/ArrayDescriptor.h"

namespace wow::io
{
    TEST(ArrayDescriptorTests, DefaultArrayIsEmpty)
    {
        const ArrayDescriptor array;

        EXPECT_EQ(array.count, 0u);
        EXPECT_EQ(array.offset, 0u);
        EXPECT_TRUE(array.empty());
    }

    TEST(ArrayDescriptorTests, NonzeroCountIsNotEmpty)
    {
        constexpr ArrayDescriptor array{ 191, 496 };

        EXPECT_FALSE(array.empty());
    }

    TEST(ArrayDescriptorTests, ZeroCountWithNonzeroOffsetIsEmpty)
    {
        constexpr ArrayDescriptor array{ 0, 496 };

        EXPECT_TRUE(array.empty());
    }

    TEST(ArrayDescriptorTests, SupportsEqualityComparison)
    {
        constexpr ArrayDescriptor a{ 191, 496 };
        constexpr ArrayDescriptor b{ 191, 496 };
        constexpr ArrayDescriptor c{ 192, 496 };
        constexpr ArrayDescriptor d{ 191, 500 };

        EXPECT_EQ(a, b);
        EXPECT_NE(a, c);
        EXPECT_NE(a, d);
    }

    TEST(ArrayDescriptorTests, ReadsDescriptor)
    {
        const std::array<std::byte, 8> data{
            std::byte{0xBF},
            std::byte{0x00},
            std::byte{0x00},
            std::byte{0x00},

            std::byte{0xF0},
            std::byte{0x01},
            std::byte{0x00},
            std::byte{0x00}
        };

        io::BinaryReader reader{ data };

        const auto result = ArrayDescriptor::read(reader);

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value().count, 191u);
        EXPECT_EQ(result.value().offset, 496u);

        EXPECT_EQ(reader.position(), 8u);
        EXPECT_TRUE(reader.eof());
    }

    TEST(ArrayDescriptorTests, ReadsFullWidthDescriptorValues)
    {
        const std::array<std::byte, 8> data{
            std::byte{0x78},
            std::byte{0x56},
            std::byte{0x34},
            std::byte{0x12},

            std::byte{0xEF},
            std::byte{0xCD},
            std::byte{0xAB},
            std::byte{0x90}
        };

        io::BinaryReader reader{ data };

        const auto result = ArrayDescriptor::read(reader);

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value().count, 0x12345678u);
        EXPECT_EQ(result.value().offset, 0x90ABCDEFu);
    }

    TEST(ArrayDescriptorTests, ReadsDescriptorFromNonzeroPosition)
    {
        const std::array<std::byte, 12> data{
            std::byte{0xFF},
            std::byte{0xFF},
            std::byte{0xFF},
            std::byte{0xFF},

            std::byte{0x03},
            std::byte{0x00},
            std::byte{0x00},
            std::byte{0x00},

            std::byte{0x20},
            std::byte{0x00},
            std::byte{0x00},
            std::byte{0x00}
        };

        io::BinaryReader reader{ data };

        ASSERT_TRUE(reader.seek(4));

        const auto result = ArrayDescriptor::read(reader);

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value().count, 3u);
        EXPECT_EQ(result.value().offset, 32u);
        EXPECT_EQ(reader.position(), 12u);
    }

    TEST(ArrayDescriptorTests, ReadsConsecutiveDescriptors)
    {
        const std::array<std::byte, 16> data{
            std::byte{1}, {}, {}, {},
            std::byte{8}, {}, {}, {},

            std::byte{2}, {}, {}, {},
            std::byte{16}, {}, {}, {}
        };

        io::BinaryReader reader{ data };

        const auto first = ArrayDescriptor::read(reader);
        const auto second = ArrayDescriptor::read(reader);

        ASSERT_TRUE(first);
        ASSERT_TRUE(second);

        EXPECT_EQ(first.value(), (ArrayDescriptor{ 1, 8 }));
        EXPECT_EQ(second.value(), (ArrayDescriptor{ 2, 16 }));

        EXPECT_TRUE(reader.eof());
    }

    TEST(ArrayDescriptorTests, RejectsTruncatedDescriptor)
    {
        for (std::size_t size = 0; size < 8; ++size)
        {
            SCOPED_TRACE(size);

            const std::vector<std::byte> data(size);

            io::BinaryReader reader{ data };

            const auto result = ArrayDescriptor::read(reader);

            ASSERT_FALSE(result);

            EXPECT_EQ(
                result.error().code,
                core::ErrorCode::OutOfBounds);

            EXPECT_EQ(reader.position(), 0u);
        }
    }

    TEST(ArrayDescriptorTests, FailedReadPreservesNonzeroPosition)
    {
        const std::array<std::byte, 11> data{};

        io::BinaryReader reader{ data };

        ASSERT_TRUE(reader.seek(4));

        const auto result = ArrayDescriptor::read(reader);

        ASSERT_FALSE(result);

        EXPECT_EQ(reader.position(), 4u);
        EXPECT_EQ(reader.remaining(), 7u);

        ASSERT_TRUE(result.error().offset.has_value());

        EXPECT_EQ(result.error().offset.value(), 4u);
    }

    TEST(ArrayDescriptorTests, CalculatesByteSize)
    {
        constexpr ArrayDescriptor array{ 191, 496 };

        const auto result = array.byteSize(48);

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value(), 9168u);
    }

    TEST(ArrayDescriptorTests, EmptyArrayHasZeroByteSize)
    {
        constexpr ArrayDescriptor array{ 0, 496 };

        const auto result = array.byteSize(48);

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value(), 0u);
    }

    TEST(ArrayDescriptorTests, SupportsSingleByteElements)
    {
        constexpr ArrayDescriptor array{ 15, 304 };

        const auto result = array.byteSize(1);

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value(), 15u);
    }

    TEST(ArrayDescriptorTests, RejectsZeroElementSize)
    {
        constexpr ArrayDescriptor array{ 191, 496 };

        const auto result = array.byteSize(0);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidArgument);
    }

    TEST(ArrayDescriptorTests, EmptyArrayRejectsZeroElementSize)
    {
        constexpr ArrayDescriptor array{ 0, 0 };

        const auto result = array.byteSize(0);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidArgument);
    }

    TEST(ArrayDescriptorTests, SupportsMaximumRepresentableByteSize)
    {
        constexpr ArrayDescriptor array{ 1, 0 };

        constexpr auto maxSize =
            std::numeric_limits<std::size_t>::max();

        const auto result = array.byteSize(maxSize);

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value(), maxSize);
    }

    TEST(ArrayDescriptorTests, RejectsMultiplicationOverflow)
    {
        constexpr ArrayDescriptor array{ 2, 496 };

        constexpr auto maxSize =
            std::numeric_limits<std::size_t>::max();

        const auto result =
            array.byteSize(maxSize / 2 + 1);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidData);

        ASSERT_TRUE(result.error().offset.has_value());

        EXPECT_EQ(result.error().offset.value(), 496u);
    }

    TEST(ArrayDescriptorTests, AcceptsMultiplicationBelowOverflow)
    {
        constexpr ArrayDescriptor array{ 2, 0 };

        constexpr auto maxSize =
            std::numeric_limits<std::size_t>::max();

        const auto result =
            array.byteSize(maxSize / 2);

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value(), maxSize - 1);
    }

    TEST(ArrayDescriptorTests, SupportsMaximumElementCount)
    {
        constexpr auto maxCount =
            std::numeric_limits<std::uint32_t>::max();

        constexpr ArrayDescriptor array{ maxCount, 0 };

        const auto result = array.byteSize(1);

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value(),
            static_cast<std::size_t>(maxCount));
    }

    TEST(ArrayDescriptorTests, ResolvesArrayWithinData)
    {
        const std::array<std::byte, 16> data{};

        constexpr ArrayDescriptor array{ 3, 4 };

        const auto result = array.resolve(data, 2);

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value().size(), 6u);
        EXPECT_EQ(result.value().data(), data.data() + 4);
    }

    TEST(ArrayDescriptorTests, ResolvesArrayAtBeginning)
    {
        const std::array<std::byte, 16> data{};

        constexpr ArrayDescriptor array{ 4, 0 };

        const auto result = array.resolve(data, 2);

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value().size(), 8u);
        EXPECT_EQ(result.value().data(), data.data());
    }

    TEST(ArrayDescriptorTests, ResolvesArrayEndingAtDataBoundary)
    {
        const std::array<std::byte, 16> data{};

        constexpr ArrayDescriptor array{ 4, 8 };

        const auto result = array.resolve(data, 2);

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value().size(), 8u);

        EXPECT_EQ(
            result.value().data() + result.value().size(),
            data.data() + data.size());
    }

    TEST(ArrayDescriptorTests, ResolvesEntireDataSpan)
    {
        const std::array<std::byte, 16> data{};

        constexpr ArrayDescriptor array{ 4, 0 };

        const auto result = array.resolve(data, 4);

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value().size(), data.size());
        EXPECT_EQ(result.value().data(), data.data());
    }

    TEST(ArrayDescriptorTests, ReturnsCorrectArrayContents)
    {
        const std::array<std::byte, 8> data{
            std::byte{0},
            std::byte{1},
            std::byte{2},
            std::byte{3},
            std::byte{4},
            std::byte{5},
            std::byte{6},
            std::byte{7}
        };

        constexpr ArrayDescriptor array{ 2, 3 };

        const auto result = array.resolve(data, 2);

        ASSERT_TRUE(result);
        ASSERT_EQ(result.value().size(), 4u);

        EXPECT_EQ(result.value()[0], std::byte{ 3 });
        EXPECT_EQ(result.value()[1], std::byte{ 4 });
        EXPECT_EQ(result.value()[2], std::byte{ 5 });
        EXPECT_EQ(result.value()[3], std::byte{ 6 });
    }

    TEST(ArrayDescriptorTests, ResolvedDataIsNonOwning)
    {
        std::array<std::byte, 8> data{};

        constexpr ArrayDescriptor array{ 2, 4 };

        const auto result = array.resolve(data, 1);

        ASSERT_TRUE(result);

        data[4] = std::byte{ 42 };

        EXPECT_EQ(result.value()[0], std::byte{ 42 });
    }

    TEST(ArrayDescriptorTests, ResolvesEmptyArray)
    {
        const std::array<std::byte, 16> data{};

        constexpr ArrayDescriptor array{ 0, 0 };

        const auto result = array.resolve(data, 4);

        ASSERT_TRUE(result);

        EXPECT_TRUE(result.value().empty());
    }

    TEST(ArrayDescriptorTests, EmptyArrayIgnoresOutOfBoundsOffset)
    {
        const std::array<std::byte, 16> data{};

        constexpr ArrayDescriptor array{ 0, 0xFFFFFFFFu };

        const auto result = array.resolve(data, 4);

        ASSERT_TRUE(result);

        EXPECT_TRUE(result.value().empty());
    }

    TEST(ArrayDescriptorTests, ResolvesEmptyArrayAgainstEmptyData)
    {
        constexpr ArrayDescriptor array{ 0, 0 };

        const auto result = array.resolve(
            std::span<const std::byte>{},
            4);

        ASSERT_TRUE(result);

        EXPECT_TRUE(result.value().empty());
    }

    TEST(ArrayDescriptorTests, SupportsUnalignedArrayOffset)
    {
        const std::array<std::byte, 16> data{};

        constexpr ArrayDescriptor array{ 2, 3 };

        const auto result = array.resolve(data, 4);

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value().size(), 8u);
        EXPECT_EQ(result.value().data(), data.data() + 3);
    }

    TEST(ArrayDescriptorTests, ResolvesRelativeToProvidedSpan)
    {
        const std::array<std::byte, 32> data{};

        const auto modelData =
            std::span<const std::byte>{ data }.subspan(8);

        constexpr ArrayDescriptor array{ 2, 4 };

        const auto result = array.resolve(modelData, 4);

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value().size(), 8u);

        EXPECT_EQ(
            result.value().data(),
            data.data() + 12);
    }

    TEST(ArrayDescriptorTests, RejectsOffsetBeyondData)
    {
        const std::array<std::byte, 16> data{};

        constexpr ArrayDescriptor array{ 1, 17 };

        const auto result = array.resolve(data, 1);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::OutOfBounds);
    }

    TEST(ArrayDescriptorTests, RejectsNonemptyArrayAtEndOfData)
    {
        const std::array<std::byte, 16> data{};

        constexpr ArrayDescriptor array{ 1, 16 };

        const auto result = array.resolve(data, 1);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::OutOfBounds);
    }

    TEST(ArrayDescriptorTests, RejectsTruncatedArray)
    {
        const std::array<std::byte, 16> data{};

        constexpr ArrayDescriptor array{ 4, 9 };

        const auto result = array.resolve(data, 2);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::OutOfBounds);

        ASSERT_TRUE(result.error().offset.has_value());

        EXPECT_EQ(result.error().offset.value(), 9u);
    }

    TEST(ArrayDescriptorTests, RejectsNonemptyArrayAgainstEmptyData)
    {
        constexpr ArrayDescriptor array{ 1, 0 };

        const auto result = array.resolve(
            std::span<const std::byte>{},
            4);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::OutOfBounds);
    }

    TEST(ArrayDescriptorTests, RejectsMaximumOffset)
    {
        const std::array<std::byte, 16> data{};

        constexpr ArrayDescriptor array{ 1, 0xFFFFFFFFu };

        const auto result = array.resolve(data, 4);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::OutOfBounds);
    }

    TEST(ArrayDescriptorTests, RejectsMaximumCountAgainstSmallData)
    {
        const std::array<std::byte, 16> data{};

        constexpr ArrayDescriptor array{ 0xFFFFFFFFu, 0 };

        const auto result = array.resolve(data, 1);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::OutOfBounds);
    }

    TEST(ArrayDescriptorTests, ResolvePropagatesZeroElementSizeError)
    {
        const std::array<std::byte, 16> data{};

        constexpr ArrayDescriptor array{ 1, 0 };

        const auto result = array.resolve(data, 0);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidArgument);
    }

    TEST(ArrayDescriptorTests, ResolvePropagatesMultiplicationOverflow)
    {
        const std::array<std::byte, 16> data{};

        constexpr ArrayDescriptor array{ 2, 0 };

        constexpr auto maxSize =
            std::numeric_limits<std::size_t>::max();

        const auto result = array.resolve(
            data,
            maxSize / 2 + 1);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidData);
    }

    TEST(ArrayDescriptorTests, RejectsRangeWithOverflowingEndOffset)
    {
        const std::array<std::byte, 16> data{};

        constexpr ArrayDescriptor array{ 1, 8 };

        constexpr auto maxSize =
            std::numeric_limits<std::size_t>::max();

        const auto result = array.resolve(data, maxSize);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::OutOfBounds);
    }

    TEST(ArrayDescriptorTests, IncompleteDescriptorReportsAbsoluteReaderPosition)
    {
        const std::array<std::byte, 8> data{};
        io::BinaryReader reader{data, 100};
        ASSERT_TRUE(reader.seek(4));
        const auto result = ArrayDescriptor::read(reader);
        ASSERT_FALSE(result);
        EXPECT_EQ(result.error().offset, 104u);
        EXPECT_EQ(reader.position(), 4u);
    }

}