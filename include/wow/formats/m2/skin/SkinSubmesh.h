#pragma once

#include <cstdint>

#include "wow/math/Vector3.h"

#include <cstddef>
#include <span>
#include <vector>
#include "wow/core/Result.h"
#include "wow/io/BinaryReader.h"
#include "wow/io/ArrayDescriptor.h"

namespace wow::formats::m2::skin
{
    struct SkinSubmesh
    {
        std::uint16_t submeshId = 0;

        std::uint16_t level = 0;

        std::uint16_t vertexStart = 0;

        std::uint16_t vertexCount = 0;

        std::uint16_t triangleStart = 0;

        std::uint16_t triangleCount = 0;

        std::uint16_t boneCount = 0;

        std::uint16_t boneStart = 0;

        std::uint16_t boneInfluences = 0;

        std::uint16_t centerBoneIndex = 0;

        math::Vector3 centerPosition;

        math::Vector3 sortCenterPosition;

        float sortRadius = 0.0f;

        constexpr bool operator==(
            const SkinSubmesh&) const noexcept = default;
    };

    class SkinSubmeshParser
    {
    public:
        [[nodiscard]]
        static core::Result<SkinSubmesh> read(
            io::BinaryReader& reader);

        [[nodiscard]]
        static core::Result<std::vector<SkinSubmesh>>
            parse(
                std::span<const std::byte> data,
                const io::ArrayDescriptor& descriptor);
    };
}
