#pragma once

#include <cstdint>
#include <span>

#include "wow/core/Result.h"
#include "wow/assets/MaterialState.h"

#include "wow/rendering/m2/M2TextureBindingResolution.h"
#include "wow/rendering/m2/M2VertexCoordinateLayout.h"
#include "wow/rendering/m2/M2PixelShaderTraits.h"

namespace wow::rendering::m2
{
    class M2TextureBindingResolver
    {
    public:
        [[nodiscard]]
        static core::Result<M2TextureBindingResolution> resolve(
            const formats::m2::skin::SkinTextureUnit& textureUnit,
            std::span<const std::uint16_t> textureLookup,
            std::span<const wow::rendering::m2::ResolvedM2Texture> textures,
            const assets::MaterialState& material,
            const wow::rendering::m2::M2VertexCoordinateLayout& coordinateLayout,
            const wow::rendering::m2::M2PixelShaderTraits& pixelTraits);
    };
}
