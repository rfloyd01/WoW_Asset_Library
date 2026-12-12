#pragma once
#include <array>
#include <cstdint>
#include <optional>
#include "wow/assets/TextureCoordinateBinding.h"

namespace wow::assets
{
    enum class ShaderKnowledge { Unresolved, RecognizedPartial };
    enum class ShaderOrigin { M2 };
    // Recognized simple shading operations; not a complete shader expression.
    enum class SimpleTextureShading { Unknown, Opaque, Modulate };
    struct ShaderProvenance
    {
        ShaderOrigin origin = ShaderOrigin::M2;
        std::uint16_t nativeId = 0;
        std::uint16_t textureCount = 0;
        std::uint8_t vertexVariant = 255;
        std::uint8_t pixelVariant = 255;
        bool operator==(const ShaderProvenance&) const = default;
    };
    struct ShaderDependencies
    {
        std::uint8_t rgbMask = 0;
        std::uint8_t alphaMask = 0;
        std::uint8_t weightMask = 0;
        bool operator==(const ShaderDependencies&) const = default;
    };
    // Partial semantic facts, not a complete shader expression or preview policy.
    struct Shader
    {
        ShaderKnowledge knowledge = ShaderKnowledge::Unresolved;
        std::array<TextureCoordinateBinding, 3> coordinates{};
        std::array<std::uint8_t, 4> coordinateOutputs{255,255,255,255};
        ShaderDependencies diffuse{}, discardAlpha{}, specular{};
        bool edgeFade = false;
        bool canDiscard = false;
        std::optional<ShaderProvenance> provenance;
        SimpleTextureShading simpleTextureShading = SimpleTextureShading::Unknown;
        bool operator==(const Shader&) const = default;

        [[nodiscard]] constexpr bool structurallyEqual(const Shader& other) const noexcept
        { return *this == other; }

        [[nodiscard]] constexpr bool hasCompleteSemantics() const noexcept
        { return false; }

        // No complete expressions are supported yet. Structural equality must
        // not be used as proof of semantic equivalence (W4/W5 follow-on).
        [[nodiscard]] constexpr bool semanticallyEquivalent(const Shader&) const noexcept
        {
            return false;
        }
    };
}
