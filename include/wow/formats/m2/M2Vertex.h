#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include "wow/math/Vector2.h"
#include "wow/math/Vector3.h"

#include <span>
#include <vector>
#include "wow/core/Result.h"
#include "wow/io/BinaryReader.h"
#include "wow/io/ArrayDescriptor.h"

namespace wow::formats::m2
{
    inline constexpr std::size_t M2VertexRecordSize = 48;

    inline constexpr std::size_t
        M2VertexBoneInfluenceCount = 4;

    inline constexpr std::size_t
        M2VertexTextureCoordinateCount = 2;

    struct M2Vertex
    {
        math::Vector3 position;

        std::array<
            std::uint8_t,
            M2VertexBoneInfluenceCount> boneWeights{};

        std::array<
            std::uint8_t,
            M2VertexBoneInfluenceCount> boneIndices{};

        math::Vector3 normal;

        std::array<
            math::Vector2,
            M2VertexTextureCoordinateCount>
            textureCoordinates{};

        constexpr bool operator==(
            const M2Vertex&) const noexcept = default;
    };

    class M2VertexParser
    {
    public:
        [[nodiscard]]
        static core::Result<M2Vertex> read(
            io::BinaryReader& reader);

        [[nodiscard]]
        static core::Result<std::vector<M2Vertex>> parse(
            std::span<const std::byte> modelData,
            const io::ArrayDescriptor& descriptor);
    };
}
