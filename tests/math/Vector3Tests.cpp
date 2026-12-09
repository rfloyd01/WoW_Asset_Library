#include <wow/math/Vector3.h>
#include <gtest/gtest.h>
#include <limits>
#include <type_traits>

namespace wow::math
{
    static_assert(std::is_aggregate_v<Vector3>);
    static_assert(std::is_trivially_copyable_v<Vector3>);
    static_assert(std::is_same_v<decltype(Vector3::x), float>);
    static_assert(std::is_same_v<decltype(Vector3::y), float>);
    static_assert(std::is_same_v<decltype(Vector3::z), float>);
    static_assert(Vector3{} == Vector3{0.0f, 0.0f, 0.0f});
    static_assert(noexcept(isFinite(Vector3{})));

    TEST(Vector3Tests, DefaultComponentsAreZero)
    {
        const Vector3 value;
        EXPECT_EQ(value, (Vector3{0.0f, 0.0f, 0.0f}));
    }

    TEST(Vector3Tests, EqualityComparesEveryComponent)
    {
        const Vector3 value{1.0f, -2.0f, 3.0f};
        EXPECT_EQ(value, (Vector3{1.0f, -2.0f, 3.0f}));
        { auto other = value; other.x += 1.0f; EXPECT_NE(value, other); }
        { auto other = value; other.y += 1.0f; EXPECT_NE(value, other); }
        { auto other = value; other.z += 1.0f; EXPECT_NE(value, other); }
    }

    TEST(Vector3Tests, AcceptsFiniteComponents)
    {
        EXPECT_TRUE(isFinite(Vector3{}));
        EXPECT_TRUE(isFinite(Vector3{1.0f, -2.0f, 3.0f}));
        const auto max = std::numeric_limits<float>::max();
        EXPECT_TRUE(isFinite(Vector3{max, -max, max}));
    }

    TEST(Vector3Tests, RejectsNonFiniteComponents)
    {
        for (const float invalid : {std::numeric_limits<float>::infinity(),
            -std::numeric_limits<float>::infinity(),
            std::numeric_limits<float>::quiet_NaN()})
        {
            { Vector3 value{}; value.x = invalid; EXPECT_FALSE(isFinite(value)); }
            { Vector3 value{}; value.y = invalid; EXPECT_FALSE(isFinite(value)); }
            { Vector3 value{}; value.z = invalid; EXPECT_FALSE(isFinite(value)); }
        }
    }
}
