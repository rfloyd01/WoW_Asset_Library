#include <wow/math/Vector2.h>
#include <gtest/gtest.h>
#include <limits>
#include <type_traits>

namespace wow::math
{
    static_assert(std::is_aggregate_v<Vector2>);
    static_assert(std::is_trivially_copyable_v<Vector2>);
    static_assert(std::is_same_v<decltype(Vector2::x), float>);
    static_assert(std::is_same_v<decltype(Vector2::y), float>);
    static_assert(Vector2{} == Vector2{0.0f, 0.0f});
    static_assert(noexcept(isFinite(Vector2{})));

    TEST(Vector2Tests, DefaultComponentsAreZero)
    {
        const Vector2 value;
        EXPECT_EQ(value, (Vector2{0.0f, 0.0f}));
    }

    TEST(Vector2Tests, EqualityComparesEveryComponent)
    {
        const Vector2 value{1.0f, -2.0f};
        EXPECT_EQ(value, (Vector2{1.0f, -2.0f}));
        { auto other = value; other.x += 1.0f; EXPECT_NE(value, other); }
        { auto other = value; other.y += 1.0f; EXPECT_NE(value, other); }
    }

    TEST(Vector2Tests, AcceptsFiniteComponents)
    {
        EXPECT_TRUE(isFinite(Vector2{}));
        EXPECT_TRUE(isFinite(Vector2{1.0f, -2.0f}));
        const auto max = std::numeric_limits<float>::max();
        EXPECT_TRUE(isFinite(Vector2{max, -max}));
    }

    TEST(Vector2Tests, RejectsNonFiniteComponents)
    {
        for (const float invalid : {std::numeric_limits<float>::infinity(),
            -std::numeric_limits<float>::infinity(),
            std::numeric_limits<float>::quiet_NaN()})
        {
            { Vector2 value{}; value.x = invalid; EXPECT_FALSE(isFinite(value)); }
            { Vector2 value{}; value.y = invalid; EXPECT_FALSE(isFinite(value)); }
        }
    }
}
