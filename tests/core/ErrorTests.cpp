#include <wow/core/Error.h>

#include <gtest/gtest.h>

#include <cstdint>
#include <string>
#include <type_traits>

namespace wow::core
{
    static_assert(std::is_aggregate_v<Error>);

    static_assert(
        std::is_same_v<
        std::underlying_type_t<ErrorCode>,
        std::uint32_t
        >
        );

    TEST(ErrorTests, DefaultErrorHasUnknownCode)
    {
        const Error error;

        EXPECT_EQ(error.code, ErrorCode::Unknown);
    }

    TEST(ErrorTests, DefaultErrorHasEmptyMessage)
    {
        const Error error;

        EXPECT_TRUE(error.message.empty());
    }

    TEST(ErrorTests, DefaultErrorHasNoOffset)
    {
        const Error error;

        EXPECT_FALSE(error.offset.has_value());
    }

    TEST(ErrorTests, ErrorCanBeAggregateInitialized)
    {
        const Error error{
            ErrorCode::OutOfBounds,
            "Invalid read.",
            128
        };

        EXPECT_EQ(error.code, ErrorCode::OutOfBounds);
        EXPECT_EQ(error.message, "Invalid read.");

        ASSERT_TRUE(error.offset.has_value());
        EXPECT_EQ(*error.offset, 128u);
    }

    TEST(ErrorTests, ErrorOffsetCanBeZero)
    {
        const Error error{
            ErrorCode::InvalidMagic,
            "Invalid magic.",
            0
        };

        ASSERT_TRUE(error.offset.has_value());
        EXPECT_EQ(*error.offset, 0u);
    }

    TEST(ErrorTests, ErrorOwnsItsMessage)
    {
        std::string message = "Original message.";

        const Error error{
            ErrorCode::InvalidData,
            message
        };

        message = "Modified message.";

        EXPECT_EQ(error.message, "Original message.");
        EXPECT_EQ(message, "Modified message.");
    }
}