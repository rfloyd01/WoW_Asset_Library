#include "wow/rendering/m2/M2CommonMaterialResolver.h"

#include <utility>
#include "wow/rendering/m2/M2ShaderResolver.h"
#include "wow/rendering/m2/M2VertexCoordinateResolver.h"
#include "wow/rendering/m2/M2PixelShaderTraitsResolver.h"
#include "wow/rendering/m2/M2TextureBindingResolver.h"

namespace wow::rendering::m2
{
    core::Result<M2BatchMaterialResolution> M2CommonMaterialResolver::resolveBatch(
        const formats::m2::skin::SkinTextureUnit& unit,
        std::span<const std::uint16_t> lookup,
        std::span<const ResolvedM2Texture> textures,
        const assets::MaterialState& state)
    {
        using Result = core::Result<M2BatchMaterialResolution>;
        M2BatchMaterialResolution result;
        result.shaderSelection = M2ShaderResolver::resolve(unit.textureCount, unit.shaderId);
        result.coordinateLayout = M2VertexCoordinateResolver::resolve(result.shaderSelection.vertexShader);
        result.pixelTraits = M2PixelShaderTraitsResolver::resolve(result.shaderSelection.pixelShader);
        auto bindings = M2TextureBindingResolver::resolve(unit, lookup, textures, state,
            result.coordinateLayout, result.pixelTraits);
        if (!bindings)
            return Result::failure(std::move(bindings).error());
        result.textureResolution = std::move(bindings).value();
        result.material = resolve(state, result.shaderSelection, result.coordinateLayout,
            result.pixelTraits, result.textureResolution);
        return Result::success(std::move(result));
    }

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
