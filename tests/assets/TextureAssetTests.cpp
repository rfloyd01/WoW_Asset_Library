#include <gtest/gtest.h>
#include "wow/assets/TextureAsset.h"
#include "wow/assets/ModelAsset.h"
#include <utility>

namespace wow::assets
{
    namespace
    {
        template<class T> concept RvaluePixels = requires(T&& t) { std::move(t).pixels(); };
        template<class T> concept RvalueData = requires(T&& t) { std::move(t).data(); };
        template<class T> concept RvalueMesh = requires(T&& t) { std::move(t).mesh(); };
        template<class T> concept RvalueMaterials = requires(T&& t) { std::move(t).materials(); };
        template<class T> concept RvalueVertices = requires(T&& t) { std::move(t).vertices(); };
        template<class T> concept RvalueMips = requires(T&& t) { std::move(t).mipmaps(); };
        static_assert(!RvaluePixels<Image> && !RvaluePixels<const Image>);
        static_assert(!RvalueData<Image> && !RvalueMesh<ModelAsset>);
        static_assert(!RvalueMaterials<ModelAsset> && !RvalueVertices<StaticMesh>);
        static_assert(!RvalueMips<TextureAsset> && !RvalueMips<const TextureAsset>);
        Image image(std::uint32_t w, std::uint32_t h) { return Image::create(w,h).value(); }
        ResourceIdentity id() { return {"classic", 42u, "texture.blp"}; }
    }
    TEST(TextureAssetTests, OwnsPartialChain)
    {
        auto result = TextureAsset::create(id(), {image(7,3), image(3,1)});
        ASSERT_TRUE(result);
        EXPECT_EQ(result.value().width(), 7u);
        EXPECT_EQ(result.value().height(), 3u);
        EXPECT_EQ(result.value().mipmapCount(), 2u);
        EXPECT_EQ(result.value().identity(), id());
        EXPECT_EQ(result.value().format(), TextureFormat::RGBA8);
    }
    TEST(TextureAssetTests, RejectsInvalidIdentity)
    { EXPECT_FALSE(TextureAsset::create({}, {image(1,1)})); }
    TEST(TextureAssetTests, RejectsEmptyChain)
    { EXPECT_FALSE(TextureAsset::create(id(), {})); }
    TEST(TextureAssetTests, RejectsIncorrectDimensions)
    { EXPECT_FALSE(TextureAsset::create(id(), {image(8,4), image(4,4)})); }
    TEST(TextureAssetTests, RejectsLevelsBeyondOnePixel)
    { EXPECT_FALSE(TextureAsset::create(id(), {image(1,1), image(1,1)})); }
    TEST(TextureAssetTests, MovesStorageAndCopiesIndependently)
    {
        std::vector<Image> levels;
        levels.push_back(image(2,1));
        const auto* pixels = levels.front().pixels().data();
        auto result = TextureAsset::create(id(), std::move(levels));
        ASSERT_TRUE(result);
        EXPECT_EQ(result.value().mipmaps()[0].pixels().data(), pixels);
        auto copy = result.value();
        EXPECT_NE(copy.mipmaps()[0].pixels().data(), pixels);
    }

    TEST(TextureAssetTests, SourceBytesUnknownByDefault)
    {
        auto result = TextureAsset::create(
            id(), { image(2, 2) });

        ASSERT_TRUE(result);
        EXPECT_FALSE(result.value().sourceBytes().has_value());
    }

    TEST(TextureAssetTests, RetainsSourceByteCount)
    {
        auto result = TextureAsset::create(
            id(), { image(2, 2) }, 4096u);

        ASSERT_TRUE(result);
        ASSERT_TRUE(result.value().sourceBytes().has_value());

        EXPECT_EQ(*result.value().sourceBytes(), 4096u);
    }

    TEST(TextureAssetTests, DistinguishesZeroFromUnknownSourceBytes)
    {
        auto result = TextureAsset::create(
            id(), { image(1, 1) }, 0u);

        ASSERT_TRUE(result);
        ASSERT_TRUE(result.value().sourceBytes().has_value());

        EXPECT_EQ(*result.value().sourceBytes(), 0u);
    }

    TEST(TextureAssetTests, SourceBytesPreservedAcrossCopyAndMove)
    {
        auto result = TextureAsset::create(
            id(), { image(2, 2) }, 1024u);

        ASSERT_TRUE(result);

        auto copy = result.value();
        auto moved = std::move(copy);

        EXPECT_EQ(
            result.value().sourceBytes(),
            moved.sourceBytes());

        ASSERT_TRUE(moved.sourceBytes().has_value());
        EXPECT_EQ(*moved.sourceBytes(), 1024u);
    }

    TEST(TextureAssetTests, SourceBytesIndependentOfMipChainLength)
    {
        auto partial = TextureAsset::create(
            id(),
            { image(4, 4) },
            2048u);

        auto complete = TextureAsset::create(
            id(),
            {
                image(4, 4),
                image(2, 2),
                image(1, 1)
            },
            2048u);

        ASSERT_TRUE(partial);
        ASSERT_TRUE(complete);

        EXPECT_EQ(partial.value().mipmapCount(), 1u);
        EXPECT_EQ(complete.value().mipmapCount(), 3u);

        EXPECT_EQ(
            partial.value().sourceBytes(),
            complete.value().sourceBytes());
    }
}
