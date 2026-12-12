#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

#include "wow/core/Result.h"
#include "wow/assets/MeshSection.h"
#include "wow/assembly/ResolvedM2RenderBatch.h"
#include "wow/rendering/m2/M2TextureResolver.h"
#include "wow/formats/m2/skin/SkinTextureUnit.h"

namespace wow::assembly
{
    class M2RenderBatchResolver
    {
    public:
        [[nodiscard]]
        static core::Result<ResolvedM2RenderBatch> resolve(
            std::size_t nativeBatchIndex,
            const formats::m2::skin::SkinTextureUnit& textureUnit,
            std::span<const assets::MeshSection> sections,
            std::span<const wow::rendering::m2::ResolvedM2Material> materials,
            std::span<const std::uint16_t> textureLookup,
            std::span<const wow::rendering::m2::ResolvedM2Texture> textures);

        [[nodiscard]]
        static core::Result<
            std::vector<ResolvedM2RenderBatch>> resolveAll(
                std::span<const formats::m2::skin::SkinTextureUnit>
                textureUnits,
                std::span<const assets::MeshSection> sections,
                std::span<const wow::rendering::m2::ResolvedM2Material> materials,
                std::span<const std::uint16_t> textureLookup,
                std::span<const wow::rendering::m2::ResolvedM2Texture> textures);
    };
}
