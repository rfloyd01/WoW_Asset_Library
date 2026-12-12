#pragma once

#include "wow/assets/RenderBatchDraft.h"
#include "wow/assembly/ResolvedM2RenderBatch.h"

namespace wow::assembly
{
    // Temporary reconstruction output; never retained by ResolvedM2Model.
    struct M2RenderBatchDraft : M2RenderBatchMetadata<rendering::m2::M2TextureBindingResolution>
    {
        assets::RenderBatchDraft batch{};

        [[nodiscard]] ResolvedM2RenderBatch diagnostics() const
        {
            return {nativeBatchIndex, resolvedMaterial, shaderSelection, coordinateLayout,
                pixelTraits, textureResolution.diagnostics()};
        }
    };
}
