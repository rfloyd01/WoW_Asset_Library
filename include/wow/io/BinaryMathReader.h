#pragma once

#include "wow/core/Result.h"
#include "wow/io/BinaryReader.h"
#include "wow/math/Vector2.h"
#include "wow/math/Vector3.h"
#include "wow/math/BoundingBox.h"

namespace wow::io
{
    [[nodiscard]]
    core::Result<math::Vector2> readVector2(BinaryReader& reader);

    [[nodiscard]]
    core::Result<math::Vector3> readVector3(BinaryReader& reader);

    [[nodiscard]]
    core::Result<math::BoundingBox> readBoundingBox(BinaryReader& reader);
}