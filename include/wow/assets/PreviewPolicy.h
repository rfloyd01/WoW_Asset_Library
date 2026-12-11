#pragma once

#include "wow/assets/Material.h"

namespace wow::assets
{
    // Existing diffuse/opacity preview approximation, not shader semantics.
    struct PreviewPolicy
    {
        [[nodiscard]] static constexpr bool includesDiscardAlpha(
            BlendMode blend, bool canDiscard) noexcept
        {
            if (blend == BlendMode::Opaque) return false;
            if (blend == BlendMode::Masked) return canDiscard;
            return true; // Includes unknown blend modes conservatively.
        }

        [[nodiscard]] static constexpr TextureChannelUsage effectiveUsage(
            const TextureBinding& binding, BlendMode blend,
            bool canDiscard) noexcept
        {
            return includesDiscardAlpha(blend, canDiscard)
                ? binding.diffuseUsage.combinedWith(binding.discardAlphaUsage)
                : binding.diffuseUsage;
        }

        [[nodiscard]] static constexpr TextureChannelUsage effectiveUsage(
            const Material& material, const TextureBinding& binding) noexcept
        {
            return effectiveUsage(binding, material.state.blendMode,
                material.shader.canDiscard);
        }
    };
}
