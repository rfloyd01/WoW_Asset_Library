#pragma once

#include <algorithm>

#include "wow/math/Vector3.h"

namespace wow::math
{
    struct BoundingBox
    {
        Vector3 min;
        Vector3 max;

        constexpr bool operator==(
            const BoundingBox&) const noexcept = default;
    };

    // Expand existing bounds to include a point. Initialize bounds from
    // the first point when accumulating a new set of finite points.
    constexpr void expand(
        BoundingBox& bounds, const Vector3& point) noexcept
    {
        bounds.min.x = std::min(bounds.min.x, point.x);
        bounds.min.y = std::min(bounds.min.y, point.y);
        bounds.min.z = std::min(bounds.min.z, point.z);
        bounds.max.x = std::max(bounds.max.x, point.x);
        bounds.max.y = std::max(bounds.max.y, point.y);
        bounds.max.z = std::max(bounds.max.z, point.z);
    }
}
