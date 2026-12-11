#pragma once

#include <cstdint>

#include "wow/assets/TextureReference.h"
#include "wow/assets/TextureSamplerState.h"
#include "wow/assets/TextureCoordinateBinding.h"
#include "wow/assets/TextureChannelUsage.h"

namespace wow::assets
{
    struct TextureBinding
    {
        std::uint32_t slot = 0;

        TextureReference reference{};
        TextureSamplerState sampler{};
        TextureCoordinateBinding coordinates{};

        TextureChannelUsage diffuseUsage{};
        TextureChannelUsage discardAlphaUsage{};
        TextureChannelUsage specularUsage{};

        [[nodiscard]]
        constexpr TextureChannelUsage
            allCalculationUsage() const noexcept
        {
            return diffuseUsage
                .combinedWith(discardAlphaUsage)
                .combinedWith(specularUsage);
        }

        [[nodiscard]]
        constexpr TextureChannelUsage
            potentialPreviewUsage() const noexcept
        {
            return diffuseUsage.combinedWith(
                discardAlphaUsage);
        }

        [[nodiscard]]
        constexpr bool isUsedByCalculations() const noexcept
        {
            return allCalculationUsage().isUsed();
        }

        [[nodiscard]]
        bool hasTextureIdentity() const noexcept
        {
            return reference.hasIdentity();
        }

        [[nodiscard]]
        constexpr bool hasKnownCoordinates() const noexcept
        {
            return coordinates.hasKnownSource();
        }

        bool operator==(
            const TextureBinding&) const = default;
    };
}