#pragma once

#include <cstddef>
#include <cstdint>

#include "wow/io/FourCC.h"
#include "wow/io/ArrayDescriptor.h"

#include <span>
#include "wow/core/Result.h"

namespace wow::formats::m2::skin
{
    inline constexpr io::FourCC SkinHeaderMagic{ "SKIN" };

    inline constexpr std::size_t SkinHeaderSize = 56;

    inline constexpr std::size_t
        SkinVertexLookupRecordSize = 2;

    inline constexpr std::size_t
        SkinTriangleIndexRecordSize = 2;

    inline constexpr std::size_t
        SkinBoneIndexRecordSize = 4;

    inline constexpr std::size_t
        SkinSubmeshRecordSize = 48;

    inline constexpr std::size_t
        SkinTextureUnitRecordSize = 24;

    struct SkinHeader
    {
        io::FourCC magic;

        io::ArrayDescriptor vertexLookup;
        io::ArrayDescriptor triangleIndices;
        io::ArrayDescriptor boneIndices;
        io::ArrayDescriptor submeshes;
        io::ArrayDescriptor textureUnits;

        std::uint32_t boneCount = 0;

        io::ArrayDescriptor shadowBatches;

        [[nodiscard]]
        constexpr std::size_t headerSize() const noexcept
        {
            return SkinHeaderSize;
        }
    };

    class SkinHeaderParser
    {
    public:
        [[nodiscard]]
        static core::Result<SkinHeader> parse(
            std::span<const std::byte> data);
    };
}
