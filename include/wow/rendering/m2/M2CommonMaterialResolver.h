#pragma once

#include "wow/assets/Material.h"
#include "wow/rendering/m2/M2CommonShaderResolver.h"
#include "wow/rendering/m2/M2TextureBindingResolution.h"

namespace wow::rendering::m2
{
    class M2CommonMaterialResolver
    {
    public:
        // Project interpreted facts without claiming complete shader semantics.
        [[nodiscard]] static assets::Material resolve(
            const assets::MaterialState& state,
            const M2ShaderSelection& selection,
            const M2VertexCoordinateLayout& layout,
            const M2PixelShaderTraits& traits,
            const M2TextureBindingResolution& textures);
    };
}
