#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

#include "wow/core/Result.h"

#include "wow/formats/m2/skin/SkinHeader.h"

namespace wow::formats::m2::skin
{
    class SkinTopologyParser;

    class SkinTopology
    {
    public:
        [[nodiscard]]
        std::span<const std::uint16_t>
            vertexLookup() const noexcept;

        [[nodiscard]]
        std::span<const std::uint16_t>
            triangleIndices() const noexcept;

        [[nodiscard]]
        std::size_t vertexLookupCount() const noexcept;

        [[nodiscard]]
        std::size_t triangleIndexCount() const noexcept;

        [[nodiscard]]
        std::size_t triangleCount() const noexcept;

        [[nodiscard]]
        core::Result<void> validateM2VertexReferences(
            std::size_t m2VertexCount) const;

        [[nodiscard]]
        std::vector<std::uint16_t>
            resolveTriangleIndices() const;

    private:
        friend class SkinTopologyParser;

        SkinTopology() = default;

        std::vector<std::uint16_t> m_vertexLookup;
        std::vector<std::uint16_t> m_triangleIndices;
    };

    class SkinTopologyParser
    {
    public:
        [[nodiscard]]
        static core::Result<SkinTopology> parse(
            std::span<const std::byte> data,
            const SkinHeader& header);
    };
}
