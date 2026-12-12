#pragma once

#include "wow/assets/Material.h"
#include "wow/core/Result.h"
#include <span>
#include "wow/rendering/m2/M2CommonShaderResolver.h"
#include "wow/rendering/m2/M2TextureBindingResolution.h"

namespace wow::rendering::m2
{
    struct M2BatchMaterialResolution
    {
        M2ShaderSelection shaderSelection;
        M2VertexCoordinateLayout coordinateLayout;
        M2PixelShaderTraits pixelTraits;
        M2TextureBindingResolution textureResolution;
        assets::Material material;
    };

    class M2CommonMaterialResolver
    {
    public:
        [[nodiscard]] static core::Result<M2BatchMaterialResolution> resolveBatch(
            const formats::m2::skin::SkinTextureUnit& unit,
            std::span<const std::uint16_t> lookup,
            std::span<const ResolvedM2Texture> textures,
            const assets::MaterialState& state);
        // Project interpreted facts without claiming complete shader semantics.
        [[nodiscard]] static assets::Material resolve(
            const assets::MaterialState& state,
            const M2ShaderSelection& selection,
            const M2VertexCoordinateLayout& layout,
            const M2PixelShaderTraits& traits,
            const M2TextureBindingResolution& textures);
    };
}
