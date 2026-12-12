#pragma once
#include "wow/assets/Shader.h"
#include "wow/assets/PreviewPolicy.h"

namespace wow::rendering
{
    // Analysis of known facts only; empty masks are not proof of no dependencies.
    struct ShaderAnalysis
    {
        assets::ShaderKnowledge knowledge;
        assets::ShaderDependencies calculations;
        assets::ShaderDependencies preview;

        [[nodiscard]] constexpr bool hasRecognizedFacts() const noexcept
        { return knowledge == assets::ShaderKnowledge::RecognizedPartial; }

        [[nodiscard]] constexpr bool hasCompleteSemantics() const noexcept
        { return false; }

        [[nodiscard]] static constexpr assets::ShaderDependencies combine(
            assets::ShaderDependencies a, assets::ShaderDependencies b) noexcept
        {
            return {static_cast<std::uint8_t>(a.rgbMask | b.rgbMask),
                static_cast<std::uint8_t>(a.alphaMask | b.alphaMask),
                static_cast<std::uint8_t>(a.weightMask | b.weightMask)};
        }

        [[nodiscard]] static constexpr ShaderAnalysis analyze(
            const assets::Shader& shader, assets::BlendMode blend) noexcept
        {
            return {shader.knowledge,
                combine(combine(shader.diffuse, shader.discardAlpha), shader.specular),
                assets::PreviewPolicy::includesDiscardAlpha(blend, shader.canDiscard)
                    ? combine(shader.diffuse, shader.discardAlpha) : shader.diffuse};
        }
    };
}
