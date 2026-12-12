#pragma once
#include "wow/rendering/ShaderAnalysis.h"

#include <array>
#include <cstddef>
#include <cstdint>

#include "wow/rendering/m2/M2PixelShader.h"
#include "wow/rendering/m2/M2ShaderDependencies.h"
#include "wow/rendering/m2/M2VertexCoordinateLayout.h"
#include "wow/assets/BlendMode.h"

namespace wow::rendering::m2
{
    inline constexpr std::uint8_t
        M2UnknownCoordinateOutput = 0xFF;

    struct M2PixelShaderTraits
    {
        M2PixelShader pixelShader =
            M2PixelShader::Unknown;

        std::array<
            std::uint8_t,
            M2PixelTextureSlotCount> coordinateOutputs
        {
            M2UnknownCoordinateOutput,
            M2UnknownCoordinateOutput,
            M2UnknownCoordinateOutput,
            M2UnknownCoordinateOutput
        };

        M2ShaderDependencies diffuse{};
        M2ShaderDependencies discardAlpha{};
        M2ShaderDependencies specular{};

        bool canDiscard = false;

        [[nodiscard]]
        constexpr bool hasKnownPixelShader() const noexcept
        {
            return isKnownPixelShader(pixelShader);
        }

        [[nodiscard]]
        constexpr bool hasKnownCoordinateOutputs() const noexcept
        {
            for (const auto output : coordinateOutputs)
            {
                if (output >= M2VertexCoordinateOutputCount)
                {
                    return false;
                }
            }

            return true;
        }

        [[nodiscard]]
        constexpr bool isRecognized() const noexcept
        {
            return hasKnownPixelShader() &&
                hasKnownCoordinateOutputs() &&
                diffuse.isValid() &&
                discardAlpha.isValid() &&
                specular.isValid();
        }

        [[nodiscard]]
        constexpr bool calculatesSpecular() const noexcept
        {
            return !specular.empty();
        }

        [[nodiscard]]
        constexpr bool calculatesDiscardAlpha() const noexcept
        {
            return !discardAlpha.empty();
        }

        [[nodiscard]]
        constexpr M2ShaderDependencies
            allCalculationDependencies() const noexcept
        {
            return diffuse
                .combinedWith(discardAlpha)
                .combinedWith(specular);
        }

        [[nodiscard]]
        constexpr M2ShaderDependencies
            previewDependencies() const noexcept
        {
            return diffuse.combinedWith(discardAlpha);
        }

        [[nodiscard]]
        constexpr bool usesDiscardAlphaForOpacity(
            assets::BlendMode blendMode) const noexcept
        {
            using Blend = assets::BlendMode;

            switch (blendMode)
            {
            case Blend::AlphaBlend:
            case Blend::Additive:
            case Blend::AlphaAdditive:
            case Blend::Modulate:
            case Blend::Modulate2x:
            case Blend::BlendAdd:
                return true;

            default:
                return false;
            }
        }

        [[nodiscard]]
        constexpr bool performsAlphaDiscard(
            assets::BlendMode blendMode) const noexcept
        {
            using Blend = assets::BlendMode;

            return canDiscard &&
                (blendMode == Blend::Masked ||
                    blendMode == Blend::Modulate ||
                    blendMode == Blend::Modulate2x);
        }

        [[nodiscard]]
        constexpr M2ShaderDependencies
            effectivePreviewDependencies(
                assets::BlendMode blendMode) const noexcept
        {
            assets::Shader shader;
            const auto convert = [](M2ShaderDependencies d) constexpr {
                return assets::ShaderDependencies{d.textureRgbMask, d.textureAlphaMask, d.textureWeightMask};
            };
            shader.diffuse = convert(diffuse);
            shader.discardAlpha = convert(discardAlpha);
            shader.specular = convert(specular);
            shader.canDiscard = canDiscard;
            const auto preview = ShaderAnalysis::analyze(shader, blendMode).preview;
            return {preview.rgbMask, preview.alphaMask, preview.weightMask};
        }

        constexpr bool operator==(
            const M2PixelShaderTraits&) const noexcept =
            default;
    };
}