#include <gtest/gtest.h>
#include "wow/rendering/m2/M2CommonShaderResolver.h"
#include "wow/rendering/m2/M2ShaderResolver.h"
#include "wow/rendering/m2/M2VertexCoordinateResolver.h"
#include "wow/rendering/m2/M2PixelShaderTraitsResolver.h"

namespace wow::rendering::m2
{
    TEST(M2CommonShaderResolverTests, PreservesRecognizedPartialFacts)
    {
        const auto selection = M2ShaderResolver::resolve(1, 0);
        const auto layout = M2VertexCoordinateResolver::resolve(selection.vertexShader);
        const auto traits = M2PixelShaderTraitsResolver::resolve(selection.pixelShader);
        const auto shader = M2CommonShaderResolver::resolve(selection, layout, traits);
        EXPECT_EQ(shader.knowledge, assets::ShaderKnowledge::RecognizedPartial);
        ASSERT_TRUE(shader.provenance.has_value());
        EXPECT_EQ(shader.provenance->nativeId, selection.nativeShaderId);
        EXPECT_EQ(shader.coordinates, layout.coordinates);
        EXPECT_EQ(shader.coordinateOutputs, traits.coordinateOutputs);
        EXPECT_EQ(shader.diffuse.rgbMask, traits.diffuse.textureRgbMask);
        EXPECT_FALSE(shader.semanticallyEquivalent(shader));
    }
    TEST(M2CommonShaderResolverTests, PreservesUnresolvedProvenance)
    {
        M2ShaderSelection selection;
        selection.nativeShaderId = 0xffff;
        const auto shader = M2CommonShaderResolver::resolve(selection, {}, {});
        EXPECT_EQ(shader.knowledge, assets::ShaderKnowledge::Unresolved);
        ASSERT_TRUE(shader.provenance.has_value());
        EXPECT_EQ(shader.provenance->nativeId, 0xffff);
        EXPECT_FALSE(shader.semanticallyEquivalent(shader));
    }
}
