#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include "wow/rendering/m2/ResolvedM2TextureBinding.h"
#include "wow/rendering/m2/M2ShaderDependencies.h"
#include "wow/formats/m2/skin/SkinTextureUnit.h"

namespace wow::rendering::m2
{
    // Retained per-slot provenance. Effective texture state is owned by ModelAsset;
    // the model-level native texture table is indexed by textureIndex.
    struct M2NativeBindingDiagnostic
    {
        std::size_t textureLookupIndex = 0;
        std::uint16_t textureIndex = 0;
        bool fullyResolved = false;

        [[nodiscard]] bool isFullyResolved() const noexcept { return fullyResolved; }
    };

    template<class Binding>
    struct M2TextureBindingState
    {
        formats::m2::skin::SkinTextureUnit nativeTextureUnit{};

        std::vector<Binding> bindings;

        bool vertexShaderRecognized = false;
        bool pixelShaderRecognized = false;
        bool blendModeRecognized = false;

        std::uint8_t undeclaredCalculationTextureMask = 0;
        std::uint8_t undeclaredPreviewTextureMask = 0;

        [[nodiscard]]
        std::size_t bindingCount() const noexcept
        {
            return bindings.size();
        }

        [[nodiscard]]
        bool hasRecognizedShaders() const noexcept
        {
            return vertexShaderRecognized &&
                pixelShaderRecognized;
        }

        [[nodiscard]]
        bool hasUndeclaredCalculationTextures() const noexcept
        {
            return undeclaredCalculationTextureMask != 0;
        }

        [[nodiscard]]
        bool hasUndeclaredPreviewTextures() const noexcept
        {
            return undeclaredPreviewTextureMask != 0;
        }

        [[nodiscard]]
        bool hasResolvedDeclaredBindings() const noexcept
        {
            if (bindings.size() !=
                nativeTextureUnit.textureCount)
            {
                return false;
            }

            for (const auto& binding : bindings)
            {
                if (!binding.isFullyResolved())
                {
                    return false;
                }
            }

            return true;
        }

        [[nodiscard]]
        bool hasResolvedBindingMetadata() const noexcept
        {
            return hasRecognizedShaders() &&
                blendModeRecognized &&
                !hasUndeclaredCalculationTextures() &&
                hasResolvedDeclaredBindings();
        }

    };

    using M2TextureBindingDiagnostics = M2TextureBindingState<M2NativeBindingDiagnostic>;

    // Aggregates are useful during rendering resolution, but are derivable
    // from retained pixel traits and material state after assembly.
    struct M2TextureBindingResolution : M2TextureBindingState<ResolvedM2TextureBinding>
    {
        M2ShaderDependencies allDependencies{};
        M2ShaderDependencies effectivePreviewDependencies{};

        [[nodiscard]] M2TextureBindingDiagnostics diagnostics() const
        {
            M2TextureBindingDiagnostics result;
            result.nativeTextureUnit = nativeTextureUnit;
            result.vertexShaderRecognized = vertexShaderRecognized;
            result.pixelShaderRecognized = pixelShaderRecognized;
            result.blendModeRecognized = blendModeRecognized;
            result.undeclaredCalculationTextureMask = undeclaredCalculationTextureMask;
            result.undeclaredPreviewTextureMask = undeclaredPreviewTextureMask;
            result.bindings.reserve(bindings.size());
            for (const auto& binding : bindings)
                result.bindings.push_back({binding.textureLookupIndex, binding.textureIndex,
                    binding.isFullyResolved()});
            return result;
        }
    };
}
