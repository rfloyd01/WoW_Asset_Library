#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <span>
#include <vector>

#include "wow/core/Error.h"
#include "wow/formats/m2/M2Array.h"

namespace wow::formats::m2
{
    TEST(M2ArrayTests, DefaultArrayIsEmpty)
    {
        const M2Array array;

        EXPECT_EQ(array.count, 0u);
        EXPECT_EQ(array.offset, 0u);
        EXPECT_TRUE(array.empty());
    }

    TEST(M2ArrayTests, NonzeroCountIsNotEmpty)
    {
        constexpr M2Array array{ 191, 496 };

        EXPECT_FALSE(array.empty());
    }

    TEST(M2ArrayTests, ZeroCountWithNonzeroOffsetIsEmpty)
    {
        constexpr M2Array array{ 0, 496 };

        EXPECT_TRUE(array.empty());
    }

    TEST(M2ArrayTests, SupportsEqualityComparison)
    {
        constexpr M2Array a{ 191, 496 };
        constexpr M2Array b{ 191, 496 };
        constexpr M2Array c{ 192, 496 };
        constexpr M2Array d{ 191, 500 };

        EXPECT_EQ(a, b);
        EXPECT_NE(a, c);
        EXPECT_NE(a, d);
    }

    TEST(M2ArrayTests, ReadsDescriptor)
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

        const auto result = M2Array::read(reader);

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value().count, 191u);
        EXPECT_EQ(result.value().offset, 496u);

        EXPECT_EQ(reader.position(), 8u);
        EXPECT_TRUE(reader.eof());
    }

    TEST(M2ArrayTests, ReadsFullWidthDescriptorValues)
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

        const auto result = M2Array::read(reader);

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value().count, 0x12345678u);
        EXPECT_EQ(result.value().offset, 0x90ABCDEFu);
    }

    TEST(M2ArrayTests, ReadsDescriptorFromNonzeroPosition)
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

        const auto result = M2Array::read(reader);

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value().count, 3u);
        EXPECT_EQ(result.value().offset, 32u);
        EXPECT_EQ(reader.position(), 12u);
    }

    TEST(M2ArrayTests, ReadsConsecutiveDescriptors)
    {
        const std::array<std::byte, 16> data{
            std::byte{1}, {}, {}, {},
            std::byte{8}, {}, {}, {},

            std::byte{2}, {}, {}, {},
            std::byte{16}, {}, {}, {}
        };

        io::BinaryReader reader{ data };

        const auto first = M2Array::read(reader);
        const auto second = M2Array::read(reader);

        ASSERT_TRUE(first);
        ASSERT_TRUE(second);

        EXPECT_EQ(first.value(), (M2Array{ 1, 8 }));
        EXPECT_EQ(second.value(), (M2Array{ 2, 16 }));

        EXPECT_TRUE(reader.eof());
    }

    TEST(M2ArrayTests, RejectsTruncatedDescriptor)
    {
        for (std::size_t size = 0; size < 8; ++size)
        {
            SCOPED_TRACE(size);

            const std::vector<std::byte> data(size);

            io::BinaryReader reader{ data };

            const auto result = M2Array::read(reader);

            ASSERT_FALSE(result);

            EXPECT_EQ(
                result.error().code,
                core::ErrorCode::OutOfBounds);

            EXPECT_EQ(reader.position(), 0u);
        }
    }

    TEST(M2ArrayTests, FailedReadPreservesNonzeroPosition)
    {
        const std::array<std::byte, 11> data{};

        io::BinaryReader reader{ data };

        ASSERT_TRUE(reader.seek(4));

        const auto result = M2Array::read(reader);

        ASSERT_FALSE(result);

        EXPECT_EQ(reader.position(), 4u);
        EXPECT_EQ(reader.remaining(), 7u);

        ASSERT_TRUE(result.error().offset.has_value());

        EXPECT_EQ(result.error().offset.value(), 4u);
    }

    TEST(M2ArrayTests, CalculatesByteSize)
    {
        constexpr M2Array array{ 191, 496 };

        const auto result = array.byteSize(48);

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value(), 9168u);
    }

    TEST(M2ArrayTests, EmptyArrayHasZeroByteSize)
    {
        constexpr M2Array array{ 0, 496 };

        const auto result = array.byteSize(48);

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value(), 0u);
    }

    TEST(M2ArrayTests, SupportsSingleByteElements)
    {
        constexpr M2Array array{ 15, 304 };

        const auto result = array.byteSize(1);

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value(), 15u);
    }

    TEST(M2ArrayTests, RejectsZeroElementSize)
    {
        constexpr M2Array array{ 191, 496 };

        const auto result = array.byteSize(0);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidArgument);
    }

    TEST(M2ArrayTests, EmptyArrayRejectsZeroElementSize)
    {
        constexpr M2Array array{ 0, 0 };

        const auto result = array.byteSize(0);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidArgument);
    }

    TEST(M2ArrayTests, SupportsMaximumRepresentableByteSize)
    {
        constexpr M2Array array{ 1, 0 };

        constexpr auto maxSize =
            std::numeric_limits<std::size_t>::max();

        const auto result = array.byteSize(maxSize);

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value(), maxSize);
    }

    TEST(M2ArrayTests, RejectsMultiplicationOverflow)
    {
        constexpr M2Array array{ 2, 496 };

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

    TEST(M2ArrayTests, AcceptsMultiplicationBelowOverflow)
    {
        constexpr M2Array array{ 2, 0 };

        constexpr auto maxSize =
            std::numeric_limits<std::size_t>::max();

        const auto result =
            array.byteSize(maxSize / 2);

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value(), maxSize - 1);
    }

    TEST(M2ArrayTests, SupportsMaximumElementCount)
    {
        constexpr auto maxCount =
            std::numeric_limits<std::uint32_t>::max();

        constexpr M2Array array{ maxCount, 0 };

        const auto result = array.byteSize(1);

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value(),
            static_cast<std::size_t>(maxCount));
    }

    TEST(M2ArrayTests, ResolvesArrayWithinData)
    {
        const std::array<std::byte, 16> data{};

        constexpr M2Array array{ 3, 4 };

        const auto result = array.resolve(data, 2);

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value().size(), 6u);
        EXPECT_EQ(result.value().data(), data.data() + 4);
    }

    TEST(M2ArrayTests, ResolvesArrayAtBeginning)
    {
        const std::array<std::byte, 16> data{};

        constexpr M2Array array{ 4, 0 };

        const auto result = array.resolve(data, 2);

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value().size(), 8u);
        EXPECT_EQ(result.value().data(), data.data());
    }

    TEST(M2ArrayTests, ResolvesArrayEndingAtDataBoundary)
    {
        const std::array<std::byte, 16> data{};

        constexpr M2Array array{ 4, 8 };

        const auto result = array.resolve(data, 2);

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value().size(), 8u);

        EXPECT_EQ(
            result.value().data() + result.value().size(),
            data.data() + data.size());
    }

    TEST(M2ArrayTests, ResolvesEntireDataSpan)
    {
        const std::array<std::byte, 16> data{};

        constexpr M2Array array{ 4, 0 };

        const auto result = array.resolve(data, 4);

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value().size(), data.size());
        EXPECT_EQ(result.value().data(), data.data());
    }

    TEST(M2ArrayTests, ReturnsCorrectArrayContents)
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

        constexpr M2Array array{ 2, 3 };

        const auto result = array.resolve(data, 2);

        ASSERT_TRUE(result);
        ASSERT_EQ(result.value().size(), 4u);

        EXPECT_EQ(result.value()[0], std::byte{ 3 });
        EXPECT_EQ(result.value()[1], std::byte{ 4 });
        EXPECT_EQ(result.value()[2], std::byte{ 5 });
        EXPECT_EQ(result.value()[3], std::byte{ 6 });
    }

    TEST(M2ArrayTests, ResolvedDataIsNonOwning)
    {
        std::array<std::byte, 8> data{};

        constexpr M2Array array{ 2, 4 };

        const auto result = array.resolve(data, 1);

        ASSERT_TRUE(result);

        data[4] = std::byte{ 42 };

        EXPECT_EQ(result.value()[0], std::byte{ 42 });
    }

    TEST(M2ArrayTests, ResolvesEmptyArray)
    {
        const std::array<std::byte, 16> data{};

        constexpr M2Array array{ 0, 0 };

        const auto result = array.resolve(data, 4);

        ASSERT_TRUE(result);

        EXPECT_TRUE(result.value().empty());
    }

    TEST(M2ArrayTests, EmptyArrayIgnoresOutOfBoundsOffset)
    {
        const std::array<std::byte, 16> data{};

        constexpr M2Array array{ 0, 0xFFFFFFFFu };

        const auto result = array.resolve(data, 4);

        ASSERT_TRUE(result);

        EXPECT_TRUE(result.value().empty());
    }

    TEST(M2ArrayTests, ResolvesEmptyArrayAgainstEmptyData)
    {
        constexpr M2Array array{ 0, 0 };

        const auto result = array.resolve(
            std::span<const std::byte>{},
            4);

        ASSERT_TRUE(result);

        EXPECT_TRUE(result.value().empty());
    }

    TEST(M2ArrayTests, SupportsUnalignedArrayOffset)
    {
        const std::array<std::byte, 16> data{};

        constexpr M2Array array{ 2, 3 };

        const auto result = array.resolve(data, 4);

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value().size(), 8u);
        EXPECT_EQ(result.value().data(), data.data() + 3);
    }

    TEST(M2ArrayTests, ResolvesRelativeToProvidedSpan)
    {
        const std::array<std::byte, 32> data{};

        const auto modelData =
            std::span<const std::byte>{ data }.subspan(8);

        constexpr M2Array array{ 2, 4 };

        const auto result = array.resolve(modelData, 4);

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value().size(), 8u);

        EXPECT_EQ(
            result.value().data(),
            data.data() + 12);
    }

    TEST(M2ArrayTests, RejectsOffsetBeyondData)
    {
        const std::array<std::byte, 16> data{};

        constexpr M2Array array{ 1, 17 };

        const auto result = array.resolve(data, 1);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::OutOfBounds);
    }

    TEST(M2ArrayTests, RejectsNonemptyArrayAtEndOfData)
    {
        const std::array<std::byte, 16> data{};

        constexpr M2Array array{ 1, 16 };

        const auto result = array.resolve(data, 1);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::OutOfBounds);
    }

    TEST(M2ArrayTests, RejectsTruncatedArray)
    {
        const std::array<std::byte, 16> data{};

        constexpr M2Array array{ 4, 9 };

        const auto result = array.resolve(data, 2);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::OutOfBounds);

        ASSERT_TRUE(result.error().offset.has_value());

        EXPECT_EQ(result.error().offset.value(), 9u);
    }

    TEST(M2ArrayTests, RejectsNonemptyArrayAgainstEmptyData)
    {
        constexpr M2Array array{ 1, 0 };

        const auto result = array.resolve(
            std::span<const std::byte>{},
            4);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::OutOfBounds);
    }

    TEST(M2ArrayTests, RejectsMaximumOffset)
    {
        const std::array<std::byte, 16> data{};

        constexpr M2Array array{ 1, 0xFFFFFFFFu };

        const auto result = array.resolve(data, 4);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::OutOfBounds);
    }

    TEST(M2ArrayTests, RejectsMaximumCountAgainstSmallData)
    {
        const std::array<std::byte, 16> data{};

        constexpr M2Array array{ 0xFFFFFFFFu, 0 };

        const auto result = array.resolve(data, 1);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::OutOfBounds);
    }

    TEST(M2ArrayTests, ResolvePropagatesZeroElementSizeError)
    {
        const std::array<std::byte, 16> data{};

        constexpr M2Array array{ 1, 0 };

        const auto result = array.resolve(data, 0);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidArgument);
    }

    TEST(M2ArrayTests, ResolvePropagatesMultiplicationOverflow)
    {
        const std::array<std::byte, 16> data{};

        constexpr M2Array array{ 2, 0 };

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

    TEST(M2ArrayTests, RejectsRangeWithOverflowingEndOffset)
    {
        const std::array<std::byte, 16> data{};

        constexpr M2Array array{ 1, 8 };

        constexpr auto maxSize =
            std::numeric_limits<std::size_t>::max();

        const auto result = array.resolve(data, maxSize);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::OutOfBounds);
    }

    TEST(M2ArrayTests, IncompleteDescriptorReportsAbsoluteReaderPosition)
    {
        const std::array<std::byte, 8> data{};
        io::BinaryReader reader{data, 100};
        ASSERT_TRUE(reader.seek(4));
        const auto result = M2Array::read(reader);
        ASSERT_FALSE(result);
        EXPECT_EQ(result.error().offset, 104u);
        EXPECT_EQ(reader.position(), 4u);
    }

}