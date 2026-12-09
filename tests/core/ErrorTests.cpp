#include <limits>
#include <wow/core/Error.h>

#include <gtest/gtest.h>

#include <cstdint>
#include <string>
#include <type_traits>
#include <utility>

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

    TEST(ErrorTests, WithContextPrependsMessage)
    {
        const Error error{
            ErrorCode::InvalidData,
            "Invalid vertex."
        };

        const auto contextual = withContext(error, "M2 parsing");

        EXPECT_EQ(contextual.message, "M2 parsing: Invalid vertex.");
    }

    TEST(ErrorTests, WithContextPreservesErrorCode)
    {
        const Error error{
            ErrorCode::OutOfBounds,
            "Invalid read."
        };

        const auto contextual = withContext(error, "Header");

        EXPECT_EQ(contextual.code, ErrorCode::OutOfBounds);
    }

    TEST(ErrorTests, WithContextPreservesOffset)
    {
        const Error error{
            ErrorCode::OutOfBounds,
            "Invalid read.",
            128
        };

        const auto contextual = withContext(error, "Header");

        ASSERT_TRUE(contextual.offset.has_value());
        EXPECT_EQ(*contextual.offset, 128u);
    }

    TEST(ErrorTests, WithContextPreservesAbsentOffset)
    {
        const Error error{
            ErrorCode::InvalidData,
            "Invalid model."
        };

        const auto contextual = withContext(error, "Model loading");

        EXPECT_FALSE(contextual.offset.has_value());
    }

    TEST(ErrorTests, WithContextDoesNotModifyOriginalError)
    {
        const Error error{
            ErrorCode::InvalidData,
            "Original message.",
            64
        };

        const auto contextual = withContext(error, "Context");

        EXPECT_EQ(error.message, "Original message.");
        EXPECT_EQ(contextual.message, "Context: Original message.");
    }

    TEST(ErrorTests, WithContextSupportsMovedErrors)
    {
        Error error{
            ErrorCode::InvalidData,
            "Invalid texture.",
            128
        };

        const auto contextual =
            withContext(std::move(error), "Texture loading");

        EXPECT_EQ(contextual.code, ErrorCode::InvalidData);
        EXPECT_EQ(contextual.message, "Texture loading: Invalid texture.");
        EXPECT_EQ(contextual.offset, 128u);
    }

    TEST(ErrorTests, WithContextSupportsNestedContext)
    {
        const Error error{
            ErrorCode::OutOfBounds,
            "Invalid read.",
            256
        };

        const auto contextual = withContext(
            withContext(error, "Vertex parsing"),
            "Model loading"
        );

        EXPECT_EQ(
            contextual.message,
            "Model loading: Vertex parsing: Invalid read."
        );

        EXPECT_EQ(contextual.code, ErrorCode::OutOfBounds);
        EXPECT_EQ(contextual.offset, 256u);
    }

    TEST(ErrorTests, AbsoluteOffsetChecksRepresentability)
    {
        constexpr auto max = (std::numeric_limits<std::size_t>::max)();
        EXPECT_EQ(absoluteOffset(100, 25), 125u);
        EXPECT_EQ(absoluteOffset(max - 1, 1), max);
        EXPECT_FALSE(absoluteOffset(max, 1));
        EXPECT_FALSE(absoluteOffset(std::nullopt, 0));
    }

    TEST(ErrorTests, RebaseErrorPreservesDiagnostic)
    {
        const Error original{ErrorCode::InvalidData, "Invalid record.", 12};
        const auto translated = rebaseError(original, 100);
        EXPECT_EQ(translated.code, original.code);
        EXPECT_EQ(translated.message, original.message);
        EXPECT_EQ(translated.offset, 112u);
        EXPECT_EQ(original.offset, 12u);
        EXPECT_EQ(withContext(translated, "Parser").offset, 112u);
    }

    TEST(ErrorTests, RebaseErrorPreservesAbsentAndOverflowedOffsets)
    {
        constexpr auto max = (std::numeric_limits<std::size_t>::max)();
        EXPECT_FALSE(rebaseError({ErrorCode::InvalidData, "Unknown", std::nullopt}, 8).offset);
        const auto error = rebaseError({ErrorCode::OutOfBounds, "Overflow", max}, 1);
        EXPECT_FALSE(error.offset);
        EXPECT_EQ(error.code, ErrorCode::OutOfBounds);
        EXPECT_EQ(error.message, "Overflow");
    }

}