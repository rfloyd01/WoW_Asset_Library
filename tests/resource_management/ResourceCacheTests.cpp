#include <gtest/gtest.h>
#include "wow/resource_management/TextureCache.h"
#include "wow/loaders/CachedModelLoader.h"
using namespace wow;
TEST(ResourceCacheTests, AliasReuseAndLifetime)
{
    auto index = std::make_shared<resource_management::AssetResourceIndex>();
    const resource_management::AssetResourceIndex::Registration entry{42,"test.blp","alias.blp"};
    ASSERT_TRUE(index->registerBatch(std::span(&entry,1)));
    resource_management::ResourceCache<int> cache(index);
    int calls = 0;
    auto load = [&](const auto&) { return core::Result<int>::success(++calls); };
    auto a = cache.get({index->dataset(),42,{}},load);
    auto b = cache.get({index->dataset(),{},"alias.blp"},load);
    ASSERT_TRUE(a); ASSERT_TRUE(b);
    EXPECT_EQ(a.value(),b.value()); EXPECT_EQ(calls,1);
    cache.clear(); EXPECT_EQ(*a.value(),1);
    auto c = cache.get({index->dataset(),42,{}},load);
    ASSERT_TRUE(c); EXPECT_EQ(*c.value(),2);
}
TEST(ResourceCacheTests, FailureNotCached)
{
    auto index = std::make_shared<resource_management::AssetResourceIndex>();
    ASSERT_TRUE(index->registerFile(42,"test.blp"));
    resource_management::ResourceCache<int> cache(index);
    int calls = 0;
    auto load = [&](const auto&) { ++calls; return core::Result<int>::failure({core::ErrorCode::InvalidData,"failure",{}}); };
    EXPECT_FALSE(cache.get({index->dataset(),42,{}},load));
    EXPECT_FALSE(cache.get({index->dataset(),42,{}},load));
    EXPECT_FALSE(cache.get({"other",42,{}},load));
    EXPECT_EQ(calls,2); EXPECT_EQ(cache.size(),0u);
}
TEST(ResourceCacheTests, ModelFailureNotCached)
{
    loaders::CachedModelLoader cache(std::make_shared<resource_management::AssetResourceIndex>());
    EXPECT_FALSE(cache.load({}, {}, {})); EXPECT_EQ(cache.size(),0u);
}
TEST(ResourceCacheTests, CentralIdentityRules)
{
    EXPECT_TRUE(assets::sameResourceKey(42,"a",42,"b"));
    EXPECT_FALSE(assets::sameResourceKey(42,"a",{},"a"));
    EXPECT_TRUE(assets::sameResourceKey(0,"a",{},"a"));
    EXPECT_FALSE(assets::sameResourceKey({},"",{},""));
}

TEST(ResourceCacheTests, NullModelIndexRemainsRejected)
{
    loaders::CachedModelLoader cache(nullptr);
    auto result = cache.load("model.m2", "manifest.json", ".");
    ASSERT_FALSE(result);
    EXPECT_EQ(result.error().code, core::ErrorCode::InvalidArgument);
    EXPECT_EQ(result.error().message, "Invalid model cache inputs.");
    EXPECT_FALSE(cache.loadIdentity({"wow.export", 42, {}}, "manifest.json", "."));
}
