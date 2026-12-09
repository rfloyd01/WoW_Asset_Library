#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>

#include "wow/core/Error.h"
#include "wow/io/ArrayValidation.h"

namespace wow::io
{
    namespace
    {
        constexpr std::array<std::byte, 32> TestData{};

        constexpr std::size_t HeaderSize = 8;
        constexpr std::size_t ElementSize = 4;

        constexpr auto OverlapMessage =
            "Test array overlaps header.";

        constexpr auto ResolveContext =
            "Invalid test array";
    }

    TEST(ArrayValidationTests, AcceptsValidArray)
    {
        const ArrayDescriptor descriptor{ 3, 12 };

        const auto result = validateArray(
            descriptor,
            TestData,
            ElementSize,
            HeaderSize,
            OverlapMessage,
            ResolveContext);

        EXPECT_TRUE(result);
    }

    TEST(ArrayValidationTests, AcceptsArrayAtHeaderBoundary)
    {
        const ArrayDescriptor descriptor{ 2, 8 };

        const auto result = validateArray(
            descriptor,
            TestData,
            ElementSize,
            HeaderSize,
            OverlapMessage,
            ResolveContext);

        EXPECT_TRUE(result);
    }

    TEST(ArrayValidationTests, AcceptsEmptyArrayWithInvalidOffset)
    {
        const ArrayDescriptor descriptor{
            0,
            std::numeric_limits<std::uint32_t>::max()
        };

        const auto result = validateArray(
            descriptor,
            TestData,
            ElementSize,
            HeaderSize,
            OverlapMessage,
            ResolveContext);

        EXPECT_TRUE(result);

        const ArrayDescriptor emptyAtZero{ 0, 0 };

        const auto zeroOffsetResult = validateArray(
            emptyAtZero,
            TestData,
            ElementSize,
            HeaderSize,
            OverlapMessage,
            ResolveContext);

        EXPECT_TRUE(zeroOffsetResult);
    }

    TEST(ArrayValidationTests, RejectsHeaderOverlap)
    {
        const ArrayDescriptor descriptor{ 1, 7 };

        const auto result = validateArray(
            descriptor,
            TestData,
            ElementSize,
            HeaderSize,
            OverlapMessage,
            ResolveContext);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidData);

        EXPECT_EQ(result.error().offset, 7u);
    }

    TEST(ArrayValidationTests, RejectsOutOfBoundsArray)
    {
        const ArrayDescriptor descriptor{ 2, 28 };

        const auto result = validateArray(
            descriptor,
            TestData,
            ElementSize,
            HeaderSize,
            OverlapMessage,
            ResolveContext);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::OutOfBounds);

        EXPECT_EQ(result.error().offset, 28u);
    }

    TEST(ArrayValidationTests, RejectsZeroElementSize)
    {
        const ArrayDescriptor descriptor{ 1, 8 };

        const auto result = validateArray(
            descriptor,
            TestData,
            0,
            HeaderSize,
            OverlapMessage,
            ResolveContext);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidArgument);

        EXPECT_EQ(
            result.error().message,
            "Invalid test array: "
            "Array element size cannot be zero.");

        EXPECT_FALSE(result.error().offset.has_value());
    }

    TEST(ArrayValidationTests, PreservesOverlapMessage)
    {
        const ArrayDescriptor descriptor{ 1, 4 };

        const auto result = validateArray(
            descriptor,
            TestData,
            ElementSize,
            HeaderSize,
            "Custom overlap diagnostic.",
            ResolveContext);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidData);

        EXPECT_EQ(
            result.error().message,
            "Custom overlap diagnostic.");

        EXPECT_EQ(result.error().offset, 4u);
    }

    TEST(ArrayValidationTests, PreservesResolutionContext)
    {
        const ArrayDescriptor descriptor{ 2, 28 };

        const auto result = validateArray(
            descriptor,
            TestData,
            ElementSize,
            HeaderSize,
            OverlapMessage,
            "Custom resolution context");

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::OutOfBounds);

        EXPECT_EQ(
            result.error().message,
            "Custom resolution context: "
            "Array exceeds available data.");

        EXPECT_EQ(result.error().offset, 28u);
    }

    TEST(ArrayValidationTests, ChecksOverlapBeforeResolution)
    {
        const ArrayDescriptor descriptor{ 100, 4 };

        const auto result = validateArray(
            descriptor,
            TestData,
            ElementSize,
            HeaderSize,
            OverlapMessage,
            ResolveContext);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidData);

        EXPECT_EQ(
            result.error().message,
            OverlapMessage);

        EXPECT_EQ(result.error().offset, 4u);
    }
}