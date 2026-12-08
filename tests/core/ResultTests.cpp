#include <gtest/gtest.h>

#include <wow/core/Result.h>

#include <cstdint>
#include <cstdlib>
#include <exception>
#include <memory>
#include <string>
#include <type_traits>
#include <utility>

namespace wow::core
{
    static_assert(std::is_same_v<
        decltype(std::declval<Result<int>&>().value()),
        int&>);

    static_assert(std::is_same_v<
        decltype(std::declval<const Result<int>&>().value()),
        const int&>);

    static_assert(std::is_same_v<
        decltype(std::declval<Result<int>&&>().value()),
        int&&>);

    static_assert(std::is_same_v<
        decltype(std::declval<const Result<int>&>().error()),
        const Error&>);

    static_assert(std::is_same_v<
        decltype(std::declval<Result<int>&&>().error()),
        Error&&>);

    static_assert(std::is_same_v<
        decltype(std::declval<const Result<void>&>().error()),
        const Error&>);

    static_assert(std::is_same_v<
        decltype(std::declval<Result<void>&&>().error()),
        Error&&>);

    namespace
    {
        void installTerminationHandler()
        {
            std::set_terminate([]() noexcept
                {
                    std::_Exit(42);
                });
        }

        Error makeTestError()
        {
            return Error{
                ErrorCode::InvalidData,
                "Test error.",
                128
            };
        }

        struct MoveTracked
        {
            int copies = 0;
            int moves = 0;

            MoveTracked() = default;

            MoveTracked(const MoveTracked& other) : copies(other.copies + 1), moves(other.moves)
            {
            }

            MoveTracked(MoveTracked&& other) noexcept : copies(other.copies), moves(other.moves + 1)
            {
            }
        };
    }

    TEST(ResultTests, SuccessfulResultContainsValue)
    {
        auto result =
            Result<std::uint32_t>::success(1024);

        ASSERT_TRUE(result);
        EXPECT_TRUE(result.hasValue());
        EXPECT_EQ(result.value(), 1024u);
    }

    TEST(ResultTests, FailedResultContainsError)
    {
        auto result =
            Result<std::uint32_t>::failure(
                Error{
                    ErrorCode::OutOfBounds,
                    "Invalid read.",
                    128
                }
            );

        ASSERT_FALSE(result);
        EXPECT_FALSE(result.hasValue());

        EXPECT_EQ(
            result.error().code,
            ErrorCode::OutOfBounds
        );

        EXPECT_EQ(
            result.error().message,
            "Invalid read."
        );

        ASSERT_TRUE(result.error().offset.has_value());
        EXPECT_EQ(*result.error().offset, 128u);
    }

    TEST(ResultTests, ErrorOffsetCanBeAbsent)
    {
        auto result = Result<int>::failure(
            Error{
                ErrorCode::FileNotFound,
                "File not found.",
                std::nullopt
            }
        );

        ASSERT_FALSE(result);
        EXPECT_FALSE(result.error().offset.has_value());
    }

    TEST(ResultTests, ValueCanBeModified)
    {
        auto result = Result<int>::success(10);

        ASSERT_TRUE(result);

        result.value() = 20;

        EXPECT_EQ(result.value(), 20);
    }

    TEST(ResultTests, SupportsMoveOnlyValues)
    {
        auto result =
            Result<std::unique_ptr<int>>::success(
                std::make_unique<int>(42)
            );

        ASSERT_TRUE(result);

        auto value = std::move(result).value();

        ASSERT_NE(value, nullptr);
        EXPECT_EQ(*value, 42);
        EXPECT_TRUE(result.hasValue());
        EXPECT_EQ(result.value(), nullptr);
    }

    TEST(ResultTests, VoidResultCanSucceed)
    {
        auto result = Result<void>::success();

        EXPECT_TRUE(result);
        EXPECT_TRUE(result.hasValue());
    }

    TEST(ResultTests, VoidResultCanFail)
    {
        auto result = Result<void>::failure(
            Error{
                ErrorCode::InvalidArgument,
                "Invalid argument.",
                std::nullopt
            }
        );

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            ErrorCode::InvalidArgument
        );
    }

    TEST(ResultTests, FailedLvalueAccessTerminates)
    {
        EXPECT_EXIT(
            {
                installTerminationHandler();
                auto result = Result<int>::failure(makeTestError());
                (void)result.value();
            },
            ::testing::ExitedWithCode(42),
            ""
        );
    }

    TEST(ResultTests, FailedConstLvalueAccessTerminates)
    {
        EXPECT_EXIT(
            {
                installTerminationHandler();
                const auto result = Result<int>::failure(makeTestError());
                (void)result.value();
            },
            ::testing::ExitedWithCode(42),
            ""
        );
    }

    TEST(ResultTests, FailedRvalueAccessTerminates)
    {
        EXPECT_EXIT(
            {
                installTerminationHandler();
                auto result = Result<int>::failure(makeTestError());
                (void)std::move(result).value();
            },
            ::testing::ExitedWithCode(42),
            ""
        );
    }

    TEST(ResultTests, SuccessfulResultErrorAccessTerminates)
    {
        EXPECT_EXIT(
            {
                installTerminationHandler();
                const auto result = Result<int>::success(42);
                (void)result.error();
            },
            ::testing::ExitedWithCode(42),
            ""
        );
    }

    TEST(ResultTests, SuccessfulResultRvalueErrorAccessTerminates)
    {
        EXPECT_EXIT(
            {
                installTerminationHandler();
                auto result = Result<int>::success(42);
                (void)std::move(result).error();
            },
            ::testing::ExitedWithCode(42),
            ""
        );
    }

    TEST(ResultTests, SuccessfulVoidResultErrorAccessTerminates)
    {
        EXPECT_EXIT(
            {
                installTerminationHandler();
                const auto result = Result<void>::success();
                (void)result.error();
            },
            ::testing::ExitedWithCode(42),
            ""
        );
    }

    TEST(ResultTests, SuccessfulVoidResultRvalueErrorAccessTerminates)
    {
        EXPECT_EXIT(
            {
                installTerminationHandler();
                auto result = Result<void>::success();
                (void)std::move(result).error();
            },
            ::testing::ExitedWithCode(42),
            ""
        );
    }

    TEST(ResultTests, SuccessFromLvalueMinimizesCopiesAndMoves)
    {
        MoveTracked value;

        auto result = Result<MoveTracked>::success(value);

        ASSERT_TRUE(result);
        EXPECT_EQ(result.value().copies, 1);
        EXPECT_EQ(result.value().moves, 1);
    }

    TEST(ResultTests, SuccessFromRvalueMinimizesMoves)
    {
        MoveTracked value;

        auto result =
            Result<MoveTracked>::success(std::move(value));

        ASSERT_TRUE(result);
        EXPECT_EQ(result.value().copies, 0);
        EXPECT_EQ(result.value().moves, 2);
    }

    TEST(ResultTests, SuccessFromTemporaryMinimizesMoves)
    {
        auto result =
            Result<MoveTracked>::success(MoveTracked{});

        ASSERT_TRUE(result);
        EXPECT_EQ(result.value().copies, 0);
        EXPECT_EQ(result.value().moves, 1);
    }

    TEST(ResultTests, ErrorCanBeMovedFromFailedResult)
    {
        auto result = Result<int>::failure(makeTestError());

        auto error = std::move(result).error();

        EXPECT_EQ(error.code, ErrorCode::InvalidData);
        EXPECT_EQ(error.message, "Test error.");
        EXPECT_EQ(error.offset, 128u);

        EXPECT_FALSE(result.hasValue());
    }

    TEST(ResultTests, ErrorCanBeMovedFromFailedVoidResult)
    {
        auto result = Result<void>::failure(makeTestError());

        auto error = std::move(result).error();

        EXPECT_EQ(error.code, ErrorCode::InvalidData);
        EXPECT_EQ(error.message, "Test error.");
        EXPECT_EQ(error.offset, 128u);

        EXPECT_FALSE(result.hasValue());
    }
}