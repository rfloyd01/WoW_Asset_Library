#pragma once

#include <cstddef>
#include <cstdint>

#include "wow/assets/RenderBatchDraft.h"
#include "wow/rendering/m2/M2MaterialResolver.h"
#include "wow/rendering/m2/M2ShaderSelection.h"
#include "wow/rendering/m2/M2VertexCoordinateLayout.h"
#include "wow/rendering/m2/M2PixelShaderTraits.h"
#include "wow/rendering/m2/M2TextureBindingResolution.h"

namespace wow::assembly
{
    struct ResolvedM2RenderBatch
    {
        std::size_t nativeBatchIndex = 0;

        wow::rendering::m2::ResolvedM2Material resolvedMaterial{};

        wow::rendering::m2::M2ShaderSelection shaderSelection{};
        wow::rendering::m2::M2VertexCoordinateLayout coordinateLayout{};
        wow::rendering::m2::M2PixelShaderTraits pixelTraits{};

        wow::rendering::m2::M2TextureBindingDiagnostics textureResolution{};

        [[nodiscard]]
        const formats::m2::skin::SkinTextureUnit&
            nativeTextureUnit() const noexcept
        {
            return textureResolution.nativeTextureUnit;
        }

        [[nodiscard]]
        std::uint16_t nativeMaterialIndex() const noexcept
        {
            return nativeTextureUnit().materialIndex;
        }

        [[nodiscard]]
        std::int8_t priority() const noexcept
        {
            return nativeTextureUnit().priority;
        }

        [[nodiscard]]
        std::uint16_t materialLayer() const noexcept
        {
            return nativeTextureUnit().materialLayer;
        }

        [[nodiscard]]
        bool hasResolvedRenderingMetadata() const noexcept
        {
            return resolvedMaterial.isFullyResolved() &&
                shaderSelection.isRecognized() &&
                coordinateLayout.isRecognized() &&
                pixelTraits.isRecognized() &&
                textureResolution.hasResolvedBindingMetadata();
        }

        // Compatibility predicate for existing diagnostics and regression consumers.
        [[nodiscard]] bool isFullyResolved() const noexcept
        { return hasResolvedRenderingMetadata(); }
    };

    // Temporary reconstruction output; never retained by ResolvedM2Model.
    struct M2RenderBatchDraft : ResolvedM2RenderBatch
    {
        assets::RenderBatchDraft batch{};
    };
}
