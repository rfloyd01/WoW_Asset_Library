#pragma once

#include "wow/rendering/m2/M2PixelShaderTraits.h"

namespace wow::rendering::m2
{
    class M2PixelShaderTraitsResolver
    {
    public:
        [[nodiscard]]
        static M2PixelShaderTraits resolve(
            M2PixelShader shader) noexcept;
    };
}