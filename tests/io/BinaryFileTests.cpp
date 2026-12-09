#include <gtest/gtest.h>


#include <wow/io/BinaryFile.h>

#include <array>
#include <chrono>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <string>
#include <system_error>
#include <type_traits>
#include <utility>

namespace wow::io
{
    static_assert(!std::is_copy_constructible_v<BinaryFile>);
    static_assert(!std::is_copy_assignable_v<BinaryFile>);

    static_assert(std::is_nothrow_move_constructible_v<BinaryFile>);
    static_assert(std::is_nothrow_move_assignable_v<BinaryFile>);

    template <typename T>
    concept CanAccessData = requires(T && file)
    {
        std::forward<T>(file).data();
    };

    template <typename T>
    concept CanAccessPath = requires(T && file)
    {
        std::forward<T>(file).path();
    };

    static_assert(CanAccessData<BinaryFile&>);
    static_assert(CanAccessData<const BinaryFile&>);
    static_assert(!CanAccessData<BinaryFile>);
    static_assert(!CanAccessData<const BinaryFile>);

    static_assert(CanAccessPath<BinaryFile&>);
    static_assert(CanAccessPath<const BinaryFile&>);
    static_assert(!CanAccessPath<BinaryFile>);
    static_assert(!CanAccessPath<const BinaryFile>);

    template <typename T>
    concept CanReleaseData = requires(T&& file)
    {
        std::forward<T>(file).releaseData();
    };

    static_assert(CanReleaseData<BinaryFile>);
    static_assert(!CanReleaseData<BinaryFile&>);
    static_assert(!CanReleaseData<const BinaryFile&>);
    static_assert(!CanReleaseData<const BinaryFile>);

    class BinaryFileTests : public ::testing::Test
    {
    protected:

        std::filesystem::path m_directory;

        void SetUp() override
        {
            const auto timestamp =
                std::chrono::steady_clock::now()
                .time_since_epoch()
                .count();

            m_directory =
                std::filesystem::temp_directory_path()
                / ("wow_asset_tests_"
                    + std::to_string(timestamp));

            ASSERT_TRUE(
                std::filesystem::create_directory(
                    m_directory
                )
            );
        }

        void TearDown() override
        {
            if (!m_directory.empty())
            {
                std::error_code ec;

                std::filesystem::remove_all(
                    m_directory,
                    ec
                );
            }
        }
    };

    TEST_F(BinaryFileTests, LoadsBinaryFile)
    {
        const auto path = m_directory / "test.bin";

        const std::array<std::byte, 4> expected{
            std::byte{0x42},
            std::byte{0x4C},
            std::byte{0x50},
            std::byte{0x32}
        };

        {
            std::ofstream stream(
                path,
                std::ios::binary
            );

            ASSERT_TRUE(stream.is_open());

            stream.write(
                reinterpret_cast<const char*>(
                    expected.data()
                    ),
                expected.size()
            );

            ASSERT_TRUE(stream.good());
        }

        auto result = BinaryFile::load(path);

        ASSERT_TRUE(result);

        const auto& file = result.value();

        EXPECT_EQ(file.size(), expected.size());
        EXPECT_FALSE(file.empty());
        EXPECT_EQ(file.path(), path);

        const auto data = file.data();

        ASSERT_EQ(data.size(), expected.size());

        for (std::size_t i = 0; i < expected.size(); ++i)
        {
            EXPECT_EQ(data[i], expected[i]);
        }
    }

    TEST_F(BinaryFileTests, LoadsEmptyFile)
    {
        const auto path = m_directory / "empty.bin";

        {
            std::ofstream stream(
                path,
                std::ios::binary
            );

            ASSERT_TRUE(stream.is_open());
        }

        auto result = BinaryFile::load(path);

        ASSERT_TRUE(result);

        EXPECT_TRUE(result.value().empty());
        EXPECT_EQ(result.value().size(), 0u);
        EXPECT_TRUE(result.value().data().empty());
    }

    TEST_F(BinaryFileTests, MissingFileReturnsError)
    {
        const auto path =
            m_directory / "nonexistent.bin";

        auto result = BinaryFile::load(path);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::FileNotFound
        );

        EXPECT_FALSE(
            result.error().offset.has_value()
        );
    }

    TEST_F(BinaryFileTests, MoveConstructionPreservesContents)
    {
        const auto path = m_directory / "source.bin";

        const std::array<std::byte, 4> expected{
            std::byte{0x42},
            std::byte{0x4C},
            std::byte{0x50},
            std::byte{0x32}
        };

        {
            std::ofstream stream(path, std::ios::binary);

            ASSERT_TRUE(stream.is_open());

            stream.write(
                reinterpret_cast<const char*>(expected.data()),
                expected.size()
            );

            ASSERT_TRUE(stream.good());
        }

        auto result = BinaryFile::load(path);

        ASSERT_TRUE(result);

        BinaryFile file(std::move(result).value());

        EXPECT_EQ(file.size(), expected.size());
        EXPECT_FALSE(file.empty());
        EXPECT_EQ(file.path(), path);

        const auto data = file.data();

        ASSERT_EQ(data.size(), expected.size());

        for (std::size_t i = 0; i < expected.size(); ++i)
        {
            EXPECT_EQ(data[i], expected[i]);
        }
    }

    TEST_F(BinaryFileTests, MoveAssignmentPreservesContents)
    {
        const auto sourcePath = m_directory / "source.bin";
        const auto destinationPath = m_directory / "destination.bin";

        const std::array<std::byte, 4> expected{
            std::byte{0x42},
            std::byte{0x4C},
            std::byte{0x50},
            std::byte{0x32}
        };

        const std::array<std::byte, 2> original{
            std::byte{0xAA},
            std::byte{0xBB}
        };

        {
            std::ofstream stream(sourcePath, std::ios::binary);

            ASSERT_TRUE(stream.is_open());

            stream.write(
                reinterpret_cast<const char*>(expected.data()),
                expected.size()
            );

            ASSERT_TRUE(stream.good());
        }

        {
            std::ofstream stream(destinationPath, std::ios::binary);

            ASSERT_TRUE(stream.is_open());

            stream.write(
                reinterpret_cast<const char*>(original.data()),
                original.size()
            );

            ASSERT_TRUE(stream.good());
        }

        auto source = BinaryFile::load(sourcePath);
        auto destination = BinaryFile::load(destinationPath);

        ASSERT_TRUE(source);
        ASSERT_TRUE(destination);

        auto& file = destination.value();

        ASSERT_EQ(file.path(), destinationPath);
        ASSERT_EQ(file.size(), original.size());

        file = std::move(source).value();

        EXPECT_EQ(file.path(), sourcePath);
        EXPECT_EQ(file.size(), expected.size());
        EXPECT_FALSE(file.empty());

        const auto data = file.data();

        ASSERT_EQ(data.size(), expected.size());

        for (std::size_t i = 0; i < expected.size(); ++i)
        {
            EXPECT_EQ(data[i], expected[i]);
        }
    }

    TEST_F(BinaryFileTests, ReleaseDataTransfersAllocation)
    {
        const auto path = m_directory / "release.bin";
        {
            std::ofstream stream(path, std::ios::binary);
            ASSERT_TRUE(stream.is_open());
            stream.write("BLP2", 4);
            ASSERT_TRUE(stream.good());
        }

        auto result = BinaryFile::load(path);
        ASSERT_TRUE(result);
        auto& file = result.value();
        const auto* original = file.data().data();

        const auto bytes = std::move(file).releaseData();

        ASSERT_EQ(bytes.size(), 4u);
        EXPECT_EQ(bytes.data(), original);
        EXPECT_EQ(bytes[0], std::byte{0x42});
        EXPECT_EQ(bytes[1], std::byte{0x4C});
        EXPECT_EQ(bytes[2], std::byte{0x50});
        EXPECT_EQ(bytes[3], std::byte{0x32});
        EXPECT_EQ(file.path(), path);
        EXPECT_TRUE(file.empty());
        EXPECT_EQ(file.size(), 0u);
        EXPECT_TRUE(file.data().empty());
    }

}
