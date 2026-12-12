#include "wow/rendering/m2/M2CommonMaterialResolver.h"

namespace wow::rendering::m2
{
    assets::Material M2CommonMaterialResolver::resolve(
        const assets::MaterialState& state,
        const M2ShaderSelection& selection,
        const M2VertexCoordinateLayout& layout,
        const M2PixelShaderTraits& traits,
        const M2TextureBindingResolution& textures)
    {
        assets::Material material;
        material.state = state;
        material.shader = M2CommonShaderResolver::resolve(selection, layout, traits);
        material.textureBindings.reserve(textures.bindingCount());
        for (const auto& binding : textures.bindings)
        {
            material.textureBindings.push_back(binding.binding);
        }
        return material;
    }
}
