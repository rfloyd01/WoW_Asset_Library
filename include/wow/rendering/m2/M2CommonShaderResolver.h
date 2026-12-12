#pragma once
#include "wow/assets/Shader.h"
#include "wow/rendering/m2/M2ShaderSelection.h"
#include "wow/rendering/m2/M2VertexCoordinateLayout.h"
#include "wow/rendering/m2/M2PixelShaderTraits.h"

namespace wow::rendering::m2
{
    class M2CommonShaderResolver
    {
    public:
        [[nodiscard]] static assets::Shader resolve(
            const M2ShaderSelection& selection,
            const M2VertexCoordinateLayout& layout,
            const M2PixelShaderTraits& traits) noexcept;
    };
}
