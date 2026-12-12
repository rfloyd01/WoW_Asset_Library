#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include "wow/assets/ModelAsset.h"

#include "wow/formats/m2/M2Header.h"
#include "wow/formats/m2/skin/SkinSubmesh.h"

#include "wow/rendering/m2/M2MaterialResolver.h"
#include "wow/rendering/m2/M2TextureResolver.h"
#include "wow/assembly/ResolvedM2RenderBatch.h"

namespace wow::assembly
{
    struct ResolvedM2Model
    {
        assets::ModelAsset model;

        formats::m2::M2Header nativeHeader;

        std::vector<formats::m2::skin::SkinSubmesh>
            nativeSubmeshes;

        std::vector<wow::rendering::m2::ResolvedM2Material>
            resolvedMaterials;

        std::vector<wow::rendering::m2::ResolvedM2Texture>
            resolvedTextures;

        std::vector<std::uint16_t>
            nativeTextureLookup;

        std::vector<std::uint32_t>
            nativeTextureFileIds;

        std::vector<ResolvedM2RenderBatch>
            resolvedRenderBatches;

        [[nodiscard]]
        std::size_t materialCount() const noexcept
        {
            return resolvedMaterials.size();
        }

        [[nodiscard]]
        std::size_t textureCount() const noexcept
        {
            return resolvedTextures.size();
        }

        [[nodiscard]]
        std::size_t resolvedBatchCount() const noexcept
        {
            std::size_t count = 0;

            for (const auto& batch :
                resolvedRenderBatches)
            {
                if (batch.hasResolvedRenderingMetadata())
                {
                    ++count;
                }
            }

            return count;
        }

        [[nodiscard]]
        std::size_t unresolvedBatchCount() const noexcept
        {
            return resolvedRenderBatches.size() -
                resolvedBatchCount();
        }

        [[nodiscard]]
        bool areAllRenderBatchesResolved() const noexcept
        {
            return unresolvedBatchCount() == 0;
        }

        [[nodiscard]]
        bool boundsMatchNativeHeader() const noexcept
        {
            return model.boundingBox() ==
                nativeHeader.boundingBox;
        }
    };
}
