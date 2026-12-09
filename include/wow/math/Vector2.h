#pragma once

#include <cmath>

namespace wow::math
{
    struct Vector2
    {
        float x = 0.0f;
        float y = 0.0f;

        constexpr bool operator==(
            const Vector2&) const noexcept = default;
    };

    [[nodiscard]] inline bool isFinite(const Vector2& value) noexcept
    {
        return std::isfinite(value.x) &&
            std::isfinite(value.y);
    }
}
