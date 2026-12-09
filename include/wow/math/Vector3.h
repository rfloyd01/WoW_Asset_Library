#pragma once

#include <cmath>

namespace wow::math
{
    struct Vector3
    {
        float x = 0.0f;
        float y = 0.0f;
        float z = 0.0f;

        constexpr bool operator==(
            const Vector3&) const noexcept = default;
    };

    [[nodiscard]] inline bool isFinite(const Vector3& value) noexcept
    {
        return std::isfinite(value.x) &&
            std::isfinite(value.y) &&
            std::isfinite(value.z);
    }
}
