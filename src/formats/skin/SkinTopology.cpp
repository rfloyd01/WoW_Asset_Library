#include "wow/formats/skin/SkinTopology.h"

#include <string>

#include "wow/core/Error.h"

namespace wow::formats::skin
{
    std::span<const std::uint16_t>
        SkinTopology::vertexLookup() const noexcept
    {
        return m_vertexLookup;
    }

    std::span<const std::uint16_t>
        SkinTopology::triangleIndices() const noexcept
    {
        return m_triangleIndices;
    }

    std::size_t
        SkinTopology::vertexLookupCount() const noexcept
    {
        return m_vertexLookup.size();
    }

    std::size_t
        SkinTopology::triangleIndexCount() const noexcept
    {
        return m_triangleIndices.size();
    }

    std::size_t
        SkinTopology::triangleCount() const noexcept
    {
        return m_triangleIndices.size() / 3;
    }

    core::Result<void>
        SkinTopology::validateM2VertexReferences(
            std::size_t m2VertexCount) const
    {
        for (std::size_t i = 0;
            i < m_vertexLookup.size();
            ++i)
        {
            const auto vertexIndex = m_vertexLookup[i];

            if (vertexIndex >= m2VertexCount)
            {
                return core::Result<void>::failure({
                    core::ErrorCode::InvalidData,
                    "SKIN vertex lookup entry " +
                        std::to_string(i) +
                        " references M2 vertex " +
                        std::to_string(vertexIndex) +
                        ", but the M2 contains only " +
                        std::to_string(m2VertexCount) +
                        " vertices.",
                    std::nullopt
                    });
            }
        }

        return core::Result<void>::success();
    }

    std::vector<std::uint16_t>
        SkinTopology::resolveTriangleIndices() const
    {
        std::vector<std::uint16_t> resolved;

        resolved.reserve(m_triangleIndices.size());

        for (const auto index : m_triangleIndices)
        {
            resolved.push_back(m_vertexLookup[index]);
        }

        return resolved;
    }
}