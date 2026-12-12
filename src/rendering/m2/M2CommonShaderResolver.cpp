#include "wow/rendering/m2/M2CommonShaderResolver.h"

namespace wow::rendering::m2
{
    assets::Shader M2CommonShaderResolver::resolve(
        const M2ShaderSelection& selection,
        const M2VertexCoordinateLayout& layout,
        const M2PixelShaderTraits& traits) noexcept
    {
        assets::Shader shader;
        shader.knowledge = selection.isRecognized() && layout.isRecognized() && traits.isRecognized()
            ? assets::ShaderKnowledge::RecognizedPartial : assets::ShaderKnowledge::Unresolved;
        shader.provenance = assets::ShaderProvenance{assets::ShaderOrigin::M2,
            selection.nativeShaderId, selection.textureCount,
            static_cast<std::uint8_t>(selection.vertexShader),
            static_cast<std::uint8_t>(selection.pixelShader)};
        shader.coordinates = layout.coordinates;
        shader.coordinateOutputs = traits.coordinateOutputs;
        shader.edgeFade = layout.edgeFade;
        shader.canDiscard = traits.canDiscard;
        const auto convert = [](const wow::rendering::m2::M2ShaderDependencies& d) {
            return assets::ShaderDependencies{d.textureRgbMask, d.textureAlphaMask, d.textureWeightMask};
        };
        shader.diffuse = convert(traits.diffuse);
        shader.discardAlpha = convert(traits.discardAlpha);
        shader.specular = convert(traits.specular);

        return shader;
    }
}
