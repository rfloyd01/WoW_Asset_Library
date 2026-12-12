#pragma once

#include "wow/rendering/m2/M2VertexCoordinateLayout.h"

namespace wow::rendering::m2
{
    class M2VertexCoordinateResolver
    {
    public:
        [[nodiscard]]
        static M2VertexCoordinateLayout resolve(
            M2VertexShader shader) noexcept;
    };
}