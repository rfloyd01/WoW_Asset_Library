#include <gtest/gtest.h>
#include "wow/rendering/ShaderAnalysis.h"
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
    TEST(M2CommonShaderResolverTests, AnalysisSeparatesPreviewAndCalculations)
    {
        assets::Shader shader;
        shader.knowledge = assets::ShaderKnowledge::RecognizedPartial;
        shader.diffuse = {1, 0, 1};
        shader.discardAlpha = {0, 2, 2};
        shader.specular = {4, 0, 4};
        const auto opaque = ShaderAnalysis::analyze(shader, assets::BlendMode::Opaque);
        EXPECT_EQ(opaque.calculations, (assets::ShaderDependencies{5, 2, 7}));
        EXPECT_EQ(opaque.preview, shader.diffuse);
        EXPECT_TRUE(opaque.hasRecognizedFacts());
        EXPECT_FALSE(opaque.hasCompleteSemantics());
        shader.canDiscard = true;
        const auto masked = ShaderAnalysis::analyze(shader, assets::BlendMode::Masked);
        EXPECT_EQ(masked.preview, (assets::ShaderDependencies{1, 2, 3}));
        EXPECT_EQ(masked.calculations, opaque.calculations);
    }
    TEST(M2CommonShaderResolverTests, StructuralEqualityDoesNotEstablishSemantics)
    {
        assets::Shader a, b;
        EXPECT_TRUE(a.structurallyEqual(b));
        EXPECT_FALSE(a.hasCompleteSemantics());
        EXPECT_FALSE(a.semanticallyEquivalent(b));
        EXPECT_FALSE(ShaderAnalysis::analyze(a, assets::BlendMode::Unknown).hasRecognizedFacts());
        b.provenance = assets::ShaderProvenance{};
        EXPECT_FALSE(a.structurallyEqual(b));
    }
}
