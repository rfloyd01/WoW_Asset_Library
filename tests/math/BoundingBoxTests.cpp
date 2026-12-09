#include <wow/math/BoundingBox.h>
#include <gtest/gtest.h>
#include <type_traits>
#include <utility>

namespace wow::math
{
    static_assert(std::is_aggregate_v<BoundingBox>);
    static_assert(std::is_trivially_copyable_v<BoundingBox>);
    static_assert(std::is_same_v<decltype(BoundingBox::min), Vector3>);
    static_assert(std::is_same_v<decltype(BoundingBox::max), Vector3>);
    static_assert(BoundingBox{} == BoundingBox{Vector3{}, Vector3{}});
    static_assert(noexcept(expand(std::declval<BoundingBox&>(), Vector3{})));
    static_assert([] {
        BoundingBox bounds{{1, 2, 3}, {1, 2, 3}};
        expand(bounds, {-1, 4, 0});
        return bounds == BoundingBox{{-1, 2, 0}, {1, 4, 3}};
    }());

    TEST(BoundingBoxTests, DefaultBoundsAreZero)
    {
        const BoundingBox bounds;
        EXPECT_EQ(bounds.min, Vector3{});
        EXPECT_EQ(bounds.max, Vector3{});
    }

    TEST(BoundingBoxTests, EqualityComparesBothCorners)
    {
        const BoundingBox bounds{{1, 2, 3}, {4, 5, 6}};
        EXPECT_EQ(bounds, (BoundingBox{{1, 2, 3}, {4, 5, 6}}));
        EXPECT_NE(bounds, (BoundingBox{{0, 2, 3}, {4, 5, 6}}));
        EXPECT_NE(bounds, (BoundingBox{{1, 2, 3}, {4, 5, 7}}));
    }

    TEST(BoundingBoxTests, ExpandsPositiveBoundsWithoutIncludingOrigin)
    {
        BoundingBox bounds{{2, 3, 4}, {2, 3, 4}};
        expand(bounds, {1, 5, 3});
        EXPECT_EQ(bounds, (BoundingBox{{1, 3, 3}, {2, 5, 4}}));
    }

    TEST(BoundingBoxTests, ExpandsNegativeBoundsWithoutIncludingOrigin)
    {
        BoundingBox bounds{{-2, -3, -4}, {-2, -3, -4}};
        expand(bounds, {-5, -1, -6});
        EXPECT_EQ(bounds, (BoundingBox{{-5, -3, -6}, {-2, -1, -4}}));
    }

    TEST(BoundingBoxTests, ExpandsBothCornersAcrossOrigin)
    {
        BoundingBox bounds{{1, 2, 3}, {1, 2, 3}};
        expand(bounds, {-1, 4, -3});
        expand(bounds, {5, -2, 6});
        EXPECT_EQ(bounds, (BoundingBox{{-1, -2, -3}, {5, 4, 6}}));
    }

    TEST(BoundingBoxTests, InteriorAndBoundaryPointsDoNotChangeBounds)
    {
        const BoundingBox original{{-1, -2, -3}, {4, 5, 6}};
        auto bounds = original;
        expand(bounds, {0, 0, 0});
        expand(bounds, original.min);
        expand(bounds, original.max);
        EXPECT_EQ(bounds, original);
    }
}
