#include <gtest/gtest.h>

#include <filesystem>
#include <system_error>

#include "wow/io/PathUtils.h"

namespace wow::io
{
    namespace fs = std::filesystem;

    // ---------------------------------------------------------
    // Lexical normalization
    // ---------------------------------------------------------

    TEST(PathUtilsTests, NormalizesRelativePath)
    {
        const fs::path input =
            fs::path("models") / "." /
            "trees" / ".." / "rock.m2";

        const fs::path expected =
            fs::path("models") / "rock.m2";

        const auto result = normalizeLexicalPath(input);

        EXPECT_EQ(result, expected);
        EXPECT_TRUE(result.is_relative());
    }

    TEST(PathUtilsTests, PreservesLeadingParentComponents)
    {
        const fs::path input =
            fs::path("..") / "models" /
            "trees" / ".." / "rock.m2";

        const fs::path expected =
            fs::path("..") / "models" / "rock.m2";

        EXPECT_EQ(normalizeLexicalPath(input), expected);
    }

    TEST(PathUtilsTests, UsesPreferredSeparators)
    {
        const fs::path input("models/trees/tree.m2");

        auto expected = input;
        expected.make_preferred();

        const auto result = normalizeLexicalPath(input);

        EXPECT_EQ(result.native(), expected.native());
    }

    TEST(PathUtilsTests, PreservesEmptyLexicalPath)
    {
        const auto result = normalizeLexicalPath({});

        EXPECT_TRUE(result.empty());
    }

    TEST(PathUtilsTests, LexicalNormalizationIsIdempotent)
    {
        const fs::path input =
            fs::path("models") / "." /
            "trees" / ".." / "rock.m2";

        const auto first = normalizeLexicalPath(input);
        const auto second = normalizeLexicalPath(first);

        EXPECT_EQ(first.native(), second.native());
    }

    // ---------------------------------------------------------
    // Absolute normalization
    // ---------------------------------------------------------

    TEST(PathUtilsTests, ConvertsRelativePathToAbsolute)
    {
        const fs::path input =
            fs::path("models") / "rock.m2";

        auto expected = fs::current_path() / input;
        expected.make_preferred();

        std::error_code error;

        const auto result =
            normalizeAbsolutePath(input, error);

        ASSERT_FALSE(error);
        EXPECT_TRUE(result.is_absolute());
        EXPECT_EQ(result, expected);
    }

    TEST(PathUtilsTests, NormalizesAbsolutePathComponents)
    {
        const fs::path input =
            fs::current_path() / "models" /
            "." / "trees" / ".." / "rock.m2";

        auto expected =
            fs::current_path() / "models" / "rock.m2";

        expected.make_preferred();

        std::error_code error;

        const auto result =
            normalizeAbsolutePath(input, error);

        ASSERT_FALSE(error);
        EXPECT_EQ(result, expected);
    }

    TEST(PathUtilsTests, DoesNotRequirePathToExist)
    {
        const fs::path input =
            fs::path("wow_path_utils_nonexistent_7f3a91") /
            "models" / "rock.m2";

        std::error_code existenceError;

        const bool exists =
            fs::exists(input, existenceError);

        ASSERT_FALSE(existenceError);
        ASSERT_FALSE(exists);

        auto expected = fs::current_path() / input;
        expected.make_preferred();

        std::error_code error;

        const auto result =
            normalizeAbsolutePath(input, error);

        ASSERT_FALSE(error);
        EXPECT_TRUE(result.is_absolute());
        EXPECT_EQ(result, expected);
    }

    TEST(PathUtilsTests, ClearsExistingErrorOnSuccess)
    {
        std::error_code error =
            std::make_error_code(
                std::errc::invalid_argument);

        ASSERT_TRUE(error);

        const auto result =
            normalizeAbsolutePath(
                fs::path("models"), error);

        EXPECT_FALSE(error);
        EXPECT_TRUE(result.is_absolute());
    }

    TEST(PathUtilsTests, AbsoluteNormalizationIsIdempotent)
    {
        const fs::path input =
            fs::path("models") / "." /
            "trees" / ".." / "rock.m2";

        std::error_code error;

        const auto first =
            normalizeAbsolutePath(input, error);

        ASSERT_FALSE(error);

        const auto second =
            normalizeAbsolutePath(first, error);

        ASSERT_FALSE(error);

        EXPECT_EQ(first.native(), second.native());
    }

    // ---------------------------------------------------------
    // Trailing separator removal
    // ---------------------------------------------------------

    TEST(PathUtilsTests, RemovesTrailingSeparator)
    {
        const fs::path expected =
            fs::path("models") / "trees";

        auto input = expected;
        input /= "";

        ASSERT_FALSE(input.has_filename());

        const auto result =
            removeTrailingSeparator(input);

        EXPECT_EQ(result, expected);
        EXPECT_TRUE(result.has_filename());
    }

    TEST(PathUtilsTests, PreservesPathWithoutTrailingSeparator)
    {
        const fs::path input =
            fs::path("models") / "trees";

        const auto result =
            removeTrailingSeparator(input);

        EXPECT_EQ(result.native(), input.native());
    }

    TEST(PathUtilsTests, PreservesFilesystemRoot)
    {
        const auto root =
            fs::current_path().root_path();

        ASSERT_FALSE(root.empty());

        const auto result =
            removeTrailingSeparator(root);

        EXPECT_EQ(result.native(), root.native());
        EXPECT_TRUE(result.is_absolute());
    }

    TEST(PathUtilsTests, PreservesEmptyPathWhenRemovingSeparator)
    {
        const auto result =
            removeTrailingSeparator({});

        EXPECT_TRUE(result.empty());
    }

    TEST(PathUtilsTests, TrailingSeparatorRemovalIsIdempotent)
    {
        auto input =
            fs::current_path() / "models";

        input /= "";

        const auto first =
            removeTrailingSeparator(input);

        const auto second =
            removeTrailingSeparator(first);

        EXPECT_TRUE(first.has_filename());
        EXPECT_EQ(first.native(), second.native());
    }
}