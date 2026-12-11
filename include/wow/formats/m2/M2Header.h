#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>

#include "wow/io/FourCC.h"
#include "wow/math/BoundingBox.h"
#include "wow/io/ArrayDescriptor.h"

#include <span>
#include "wow/core/Result.h"

namespace wow::formats::m2
{
    inline constexpr io::FourCC M2HeaderMagic{ "MD20" };

    inline constexpr std::uint32_t M2SupportedVersion = 272;

    inline constexpr std::size_t M2BaseHeaderSize = 304;
    inline constexpr std::size_t M2ExtendedHeaderSize = 312;

    inline constexpr std::uint32_t
        M2FlagUseTextureCombinerCombos = 0x08u;

    struct M2Header
    {
        io::FourCC magic;
        std::uint32_t version = 0;

        io::ArrayDescriptor nameDescriptor;
        std::string name;

        std::uint32_t globalFlags = 0;

        io::ArrayDescriptor globalSequences;
        io::ArrayDescriptor animations;
        io::ArrayDescriptor animationLookup;

        io::ArrayDescriptor bones;
        io::ArrayDescriptor keyBoneLookup;

        io::ArrayDescriptor vertices;

        std::uint32_t skinProfileCount = 0;

        io::ArrayDescriptor colors;
        io::ArrayDescriptor textures;
        io::ArrayDescriptor textureWeights;
        io::ArrayDescriptor textureTransforms;

        io::ArrayDescriptor replaceableTextureLookup;

        io::ArrayDescriptor materials;

        io::ArrayDescriptor boneLookup;
        io::ArrayDescriptor textureLookup;
        io::ArrayDescriptor textureCoordinateLookup;
        io::ArrayDescriptor textureWeightLookup;
        io::ArrayDescriptor textureTransformLookup;

        math::BoundingBox boundingBox;
        float boundingSphereRadius = 0.0f;

        math::BoundingBox collisionBox;
        float collisionSphereRadius = 0.0f;

        io::ArrayDescriptor collisionIndices;
        io::ArrayDescriptor collisionVertices;
        io::ArrayDescriptor collisionNormals;

        io::ArrayDescriptor attachments;
        io::ArrayDescriptor attachmentLookup;

        io::ArrayDescriptor events;
        io::ArrayDescriptor lights;

        io::ArrayDescriptor cameras;
        io::ArrayDescriptor cameraLookup;

        io::ArrayDescriptor ribbonEmitters;
        io::ArrayDescriptor particleEmitters;

        std::optional<io::ArrayDescriptor> textureCombinerCombos;

        [[nodiscard]]
        constexpr bool hasTextureCombinerCombos()
            const noexcept
        {
            return
                (globalFlags &
                    M2FlagUseTextureCombinerCombos) != 0;
        }

        [[nodiscard]]
        constexpr std::size_t headerSize()
            const noexcept
        {
            return hasTextureCombinerCombos()
                ? M2ExtendedHeaderSize
                : M2BaseHeaderSize;
        }
    };

    class M2HeaderParser
    {
    public:
        [[nodiscard]]
        static core::Result<M2Header> parse(
            std::span<const std::byte> modelData);
    };
}
