#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <optional>
#include <vector>

#include "wow/core/Error.h"
#include "wow/core/Result.h"
#include "wow/io/ArrayParser.h"

namespace wow::io
{
    namespace
    {
        constexpr std::array<std::byte, 8> TestData{
            std::byte{0x01},
            std::byte{0x00},
            std::byte{0x02},
            std::byte{0x00},
            std::byte{0x03},
            std::byte{0x00},
            std::byte{0x04},
            std::byte{0x00}
        };

        constexpr auto ElementSize = sizeof(std::uint16_t);

        constexpr auto CapacityMessage =
            "Test array count exceeds vector capacity.";

        core::Result<std::uint16_t> readElement(
            BinaryReader& reader)
        {
            return reader.read<std::uint16_t>();
        }
    }

    TEST(ArrayParserTests, ParsesMultipleRecords)
    {
        const ArrayDescriptor descriptor{ 4, 0 };

        const auto result = parseArray<std::uint16_t>(
            TestData,
            descriptor,
            ElementSize,
            CapacityMessage,
            readElement);

        ASSERT_TRUE(result);

        const std::vector<std::uint16_t> expected{
            1, 2, 3, 4
        };

        EXPECT_EQ(result.value(), expected);
    }

    TEST(ArrayParserTests, ParsesRecordsAtNonzeroOffset)
    {
        const ArrayDescriptor descriptor{ 2, 4 };

        const auto result = parseArray<std::uint16_t>(
            TestData,
            descriptor,
            ElementSize,
            CapacityMessage,
            readElement);

        ASSERT_TRUE(result);

        const std::vector<std::uint16_t> expected{
            3, 4
        };

        EXPECT_EQ(result.value(), expected);
    }

    TEST(ArrayParserTests, SupportsMoveOnlyElements)
    {
        using Element = std::unique_ptr<std::uint16_t>;
        using Result = core::Result<Element>;

        const ArrayDescriptor descriptor{ 2, 0 };

        const auto result = parseArray<Element>(
            TestData,
            descriptor,
            ElementSize,
            CapacityMessage,
            [](BinaryReader& reader) -> Result
            {
                auto value = reader.read<std::uint16_t>();

                if (!value)
                {
                    return Result::failure(
                        std::move(value).error());
                }

                return Result::success(
                    std::make_unique<std::uint16_t>(
                        value.value()));
            });

        ASSERT_TRUE(result);
        ASSERT_EQ(result.value().size(), 2u);

        ASSERT_NE(result.value()[0], nullptr);
        ASSERT_NE(result.value()[1], nullptr);

        EXPECT_EQ(*result.value()[0], 1u);
        EXPECT_EQ(*result.value()[1], 2u);
    }

    TEST(ArrayParserTests, EmptyArrayDoesNotInvokeCallback)
    {
        const ArrayDescriptor descriptor{
            0,
            std::numeric_limits<std::uint32_t>::max()
        };

        std::size_t callbackCount = 0;

        const auto result = parseArray<std::uint16_t>(
            TestData,
            descriptor,
            ElementSize,
            CapacityMessage,
            [&](BinaryReader& reader)
            {
                ++callbackCount;
                return readElement(reader);
            });

        ASSERT_TRUE(result);

        EXPECT_TRUE(result.value().empty());
        EXPECT_EQ(callbackCount, 0u);
    }

    TEST(ArrayParserTests, RejectsZeroElementSize)
    {
        const ArrayDescriptor descriptor{ 1, 0 };

        const auto result = parseArray<std::uint16_t>(
            TestData,
            descriptor,
            0,
            CapacityMessage,
            readElement);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidArgument);

        EXPECT_EQ(
            result.error().message,
            "Array element size cannot be zero.");

        EXPECT_FALSE(result.error().offset.has_value());
    }

    TEST(ArrayParserTests, RejectsOutOfBoundsArray)
    {
        const ArrayDescriptor descriptor{ 2, 6 };

        const auto result = parseArray<std::uint16_t>(
            TestData,
            descriptor,
            ElementSize,
            CapacityMessage,
            readElement);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::OutOfBounds);

        EXPECT_EQ(
            result.error().message,
            "Array exceeds available data.");

        EXPECT_EQ(result.error().offset, 6u);
    }

    TEST(ArrayParserTests, RejectsByteSizeOverflow)
    {
        const ArrayDescriptor descriptor{ 2, 4 };

        const auto result = parseArray<std::uint16_t>(
            TestData,
            descriptor,
            std::numeric_limits<std::size_t>::max(),
            CapacityMessage,
            readElement);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidData);

        EXPECT_EQ(
            result.error().message,
            "Array byte size exceeds size_t range.");

        EXPECT_EQ(result.error().offset, 4u);
    }

    TEST(ArrayParserTests, InvalidArrayDoesNotInvokeCallback)
    {
        const ArrayDescriptor descriptor{ 5, 0 };

        std::size_t callbackCount = 0;

        const auto result = parseArray<std::uint16_t>(
            TestData,
            descriptor,
            ElementSize,
            CapacityMessage,
            [&](BinaryReader& reader)
            {
                ++callbackCount;
                return readElement(reader);
            });

        ASSERT_FALSE(result);

        EXPECT_EQ(callbackCount, 0u);
    }

    TEST(ArrayParserTests, PreservesResolutionContext)
    {
        const ArrayDescriptor descriptor{ 2, 6 };

        const auto result = parseArray<std::uint16_t>(
            TestData,
            descriptor,
            ElementSize,
            CapacityMessage,
            readElement,
            "Invalid test array");

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::OutOfBounds);

        EXPECT_EQ(
            result.error().message,
            "Invalid test array: Array exceeds available data.");

        EXPECT_EQ(result.error().offset, 6u);
    }

    TEST(ArrayParserTests, PreservesElementError)
    {
        const ArrayDescriptor descriptor{ 1, 4 };

        const core::Error expectedError{
            core::ErrorCode::InvalidData,
            "Invalid test record.",
            4u
        };

        const auto result = parseArray<std::uint16_t>(
            TestData,
            descriptor,
            ElementSize,
            CapacityMessage,
            [&](BinaryReader&)
            {
                return core::Result<std::uint16_t>::failure(
                    expectedError);
            },
            "Invalid test array");

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            expectedError.code);

        EXPECT_EQ(
            result.error().message,
            expectedError.message);

        EXPECT_EQ(
            result.error().offset,
            expectedError.offset);
    }

    TEST(ArrayParserTests, StopsAfterElementFailure)
    {
        const ArrayDescriptor descriptor{ 4, 0 };

        std::size_t callbackCount = 0;

        const auto result = parseArray<std::uint16_t>(
            TestData,
            descriptor,
            ElementSize,
            CapacityMessage,
            [&](BinaryReader& reader)
            -> core::Result<std::uint16_t>
            {
                ++callbackCount;

                if (callbackCount == 2)
                {
                    return core::Result<std::uint16_t>::failure({
                        core::ErrorCode::InvalidData,
                        "Invalid test record.",
                        reader.absolutePosition()
                        });
                }

                return readElement(reader);
            });

        ASSERT_FALSE(result);

        EXPECT_EQ(callbackCount, 2u);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidData);

        EXPECT_EQ(result.error().offset, 2u);
    }

    TEST(ArrayParserTests, PreservesAbsoluteReaderPosition)
    {
        const ArrayDescriptor descriptor{ 2, 4 };

        std::vector<std::size_t> relativePositions;
        std::vector<std::optional<std::size_t>> absolutePositions;

        const auto result = parseArray<std::uint16_t>(
            TestData,
            descriptor,
            ElementSize,
            CapacityMessage,
            [&](BinaryReader& reader)
            {
                relativePositions.push_back(
                    reader.position());

                absolutePositions.push_back(
                    reader.absolutePosition());

                return readElement(reader);
            });

        ASSERT_TRUE(result);

        const std::vector<std::size_t> expectedRelative{
            0, 2
        };

        const std::vector<std::optional<std::size_t>>
            expectedAbsolute{ 4u, 6u };

        EXPECT_EQ(relativePositions, expectedRelative);
        EXPECT_EQ(absolutePositions, expectedAbsolute);
    }

    TEST(ArrayParserTests, ReaderIsBoundedToArray)
    {
        const ArrayDescriptor descriptor{ 1, 2 };

        const auto result = parseArray<std::uint32_t>(
            TestData,
            descriptor,
            ElementSize,
            CapacityMessage,
            [](BinaryReader& reader)
            {
                EXPECT_EQ(reader.size(), 2u);
                EXPECT_EQ(reader.remaining(), 2u);

                return reader.read<std::uint32_t>();
            });

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::OutOfBounds);

        EXPECT_EQ(
            result.error().message,
            "Primitive read exceeds binary data.");

        EXPECT_EQ(result.error().offset, 2u);
    }
}