#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include "wow/rendering/m2/ResolvedM2TextureBinding.h"
#include "wow/rendering/m2/M2ShaderDependencies.h"
#include "wow/formats/m2/skin/SkinTextureUnit.h"

namespace wow::rendering::m2
{
    struct M2TextureBindingDiagnostics
    {
        formats::m2::skin::SkinTextureUnit nativeTextureUnit{};

        std::vector<ResolvedM2TextureBinding> bindings;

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

        // Compatibility predicate: metadata resolution, not shader completeness.
        [[nodiscard]] bool isFullyResolved() const noexcept
        { return hasResolvedBindingMetadata(); }
    };

    // Aggregates are useful during rendering resolution, but are derivable
    // from retained pixel traits and material state after assembly.
    struct M2TextureBindingResolution : M2TextureBindingDiagnostics
    {
        M2ShaderDependencies allDependencies{};
        M2ShaderDependencies effectivePreviewDependencies{};
    };
}
