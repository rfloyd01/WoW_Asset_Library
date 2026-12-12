#include <gtest/gtest.h>
#include <array>
#include <type_traits>
#include "../fixtures/FilesystemFixture.h"
#include "wow/resource_management/FilesystemResourceProvider.h"

namespace wow::resource_management
{
    static_assert(!std::is_copy_constructible_v<BinaryResource>);
    TEST(ResourceProviderTests, TransfersStorageWithoutCopy)
    {
        std::vector<std::byte> bytes{std::byte{42}};
        const auto* address = bytes.data();
        BinaryResource resource(std::move(bytes));
        EXPECT_EQ(resource.data().data(), address);
        auto released = std::move(resource).releaseData();
        EXPECT_EQ(released.data(), address);
        EXPECT_EQ(resource.size(), 0u);
    }
    TEST(ResourceProviderTests, ReadsAliasesAndRetainsIndex)
    {
        tests::fixtures::TemporaryDirectory directory;
        auto path = directory.path() / "data.bin";
        const std::array bytes{std::byte{42}};
        ASSERT_TRUE(tests::fixtures::writeFile(path, bytes));
        auto index = std::make_shared<AssetResourceIndex>("test");
        const std::array entries{AssetResourceIndex::Registration{7, path, "data.bin"}};
        ASSERT_TRUE(index->registerBatch(entries));
        FilesystemResourceProvider provider(index);
        index.reset();
        auto result = provider.read({"test", {}, "data.bin"});
        ASSERT_TRUE(result);
        ASSERT_EQ(result.value().size(), 1u);
        EXPECT_EQ(result.value().data()[0], std::byte{42});
        EXPECT_TRUE(provider.read({"test", 7, {}}));
        EXPECT_FALSE(provider.read({"other", 7, {}}));
        EXPECT_FALSE(provider.read({"test", {}, "unknown"}));
        std::filesystem::remove(path);
        EXPECT_FALSE(provider.read({"test", 7, {}}));
        EXPECT_EQ(result.value().data()[0], std::byte{42});
    }
    TEST(ResourceProviderTests, RejectsNullIndex)
    {
        FilesystemResourceProvider provider(nullptr);
        auto result = provider.read({"test", 7, {}});
        ASSERT_FALSE(result);
        EXPECT_EQ(result.error().code, core::ErrorCode::InvalidArgument);
    }
}
