#include <gtest/gtest.h>
#include "wow/loaders/AssetLoadingContext.h"
using namespace wow;
namespace {
class FailingProvider final : public resource_management::ResourceProvider {
public:
    mutable int calls = 0;
    core::Result<resource_management::BinaryResource> read(const assets::ResourceIdentity&) const override {
        ++calls;
        return core::Result<resource_management::BinaryResource>::failure({core::ErrorCode::InvalidData, "test failure", {}});
    }
};
}
TEST(AssetLoadingContextTests, DefaultSessionOwnsResources) {
    loaders::AssetLoadingContext context;
    ASSERT_TRUE(context.index()); ASSERT_TRUE(context.provider());
    EXPECT_EQ(context.textures().size(), 0u);
    context.clearCaches();
}
TEST(AssetLoadingContextTests, InjectedProviderAndIndexAreShared) {
    auto index = std::make_shared<resource_management::AssetResourceIndex>();
    auto provider = std::make_shared<FailingProvider>();
    ASSERT_TRUE(index->registerFile(42, "test.blp"));
    loaders::AssetLoadingContext context(index, provider);
    EXPECT_EQ(context.index(), index);
    EXPECT_EQ(context.provider(), provider);
    EXPECT_FALSE(context.textures().load({index->dataset(),42,{}}));
    EXPECT_FALSE(context.textures().load({index->dataset(),42,{}}));
    EXPECT_EQ(provider->calls, 2);
    EXPECT_EQ(context.textures().size(), 0u);
}
TEST(AssetLoadingContextTests, TextureLoaderPreservesProviderFailure) {
    FailingProvider provider;
    auto result = loaders::TextureLoader::load(provider, {"test",42,{}});
    ASSERT_FALSE(result);
    EXPECT_EQ(provider.calls, 1);
}
