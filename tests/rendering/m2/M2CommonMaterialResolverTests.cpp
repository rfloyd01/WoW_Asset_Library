#include <gtest/gtest.h>
#include "wow/rendering/m2/M2CommonMaterialResolver.h"
#include "wow/rendering/m2/M2ShaderResolver.h"
#include "wow/rendering/m2/M2VertexCoordinateResolver.h"
#include "wow/rendering/m2/M2PixelShaderTraitsResolver.h"

namespace wow::rendering::m2
{
    TEST(M2CommonMaterialResolverTests, PreservesStateShaderAndBindingOrder)
    {
        assets::MaterialState state;
        const auto selection = M2ShaderResolver::resolve(1, 0);
        const auto layout = M2VertexCoordinateResolver::resolve(selection.vertexShader);
        const auto traits = M2PixelShaderTraitsResolver::resolve(selection.pixelShader);
        M2TextureBindingResolution textures;
        textures.bindings.resize(2);
        textures.bindings[0].binding.slot = 0;
        textures.bindings[1].binding.slot = 1;
        const auto material = M2CommonMaterialResolver::resolve(state, selection, layout, traits, textures);
        EXPECT_EQ(material.state, state);
        EXPECT_EQ(material.shader, M2CommonShaderResolver::resolve(selection, layout, traits));
        ASSERT_EQ(material.textureBindings.size(), 2u);
        EXPECT_EQ(material.textureBindings[0], textures.bindings[0].binding);
        EXPECT_EQ(material.textureBindings[1], textures.bindings[1].binding);
    }
    TEST(M2CommonMaterialResolverTests, PreservesUnresolvedShaderWithNoBindings)
    {
        M2ShaderSelection selection;
        selection.nativeShaderId = 0xffff;
        const auto material = M2CommonMaterialResolver::resolve({}, selection, {}, {}, {});
        EXPECT_EQ(material.shader.knowledge, assets::ShaderKnowledge::Unresolved);
        ASSERT_TRUE(material.shader.provenance.has_value());
        EXPECT_EQ(material.shader.provenance->nativeId, 0xffff);
        EXPECT_TRUE(material.textureBindings.empty());
        EXPECT_FALSE(material.shader.semanticallyEquivalent(material.shader));
    }
}
