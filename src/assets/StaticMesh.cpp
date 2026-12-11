#include "wow/assets/StaticMesh.h"

#include <string>
#include <utility>

#include "wow/core/Error.h"

namespace wow::assets
{
    namespace
    {
        math::BoundingBox calculateBoundingBox(
            std::span<const MeshVertex> vertices)
        {
            if (vertices.empty())
            {
                return {};
            }

            math::BoundingBox bounds{
                vertices.front().position,
                vertices.front().position
            };

            for (const auto& vertex : vertices)
            {
                math::expand(bounds, vertex.position);
            }

            return bounds;
        }
    }

    StaticMesh::StaticMesh(
        std::vector<MeshVertex> vertices,
        std::vector<std::uint32_t> indices,
        math::BoundingBox boundingBox)
        : m_vertices(std::move(vertices)),
        m_indices(std::move(indices)),
        m_boundingBox(boundingBox)
    {
    }

    core::Result<StaticMesh> StaticMesh::create(
        std::vector<MeshVertex> vertices,
        std::vector<std::uint32_t> indices,
        std::vector<MeshSection> sections)
    {
        if (indices.size() % 3 != 0)
        {
            return core::Result<StaticMesh>::failure({
                core::ErrorCode::InvalidData,
                "Mesh index count is not divisible by three.",
                std::nullopt
                });
        }

        for (std::size_t i = 0;
            i < vertices.size();
            ++i)
        {
            if (!math::isFinite(vertices[i].position))
            {
                return core::Result<StaticMesh>::failure({
                    core::ErrorCode::InvalidData,
                    "Mesh vertex " +
                        std::to_string(i) +
                        " contains a non-finite position.",
                    std::nullopt
                    });
            }
            if (!math::isFinite(vertices[i].normal))
            {
                return core::Result<StaticMesh>::failure({
                    core::ErrorCode::InvalidData,
                    "Mesh vertex " + std::to_string(i) + " contains a non-finite normal.",
                    std::nullopt});
            }
            for (std::size_t uv = 0; uv < MeshTextureCoordinateCount; ++uv)
            {
                if (!math::isFinite(vertices[i].textureCoordinates[uv]))
                {
                    return core::Result<StaticMesh>::failure({
                        core::ErrorCode::InvalidData,
                        "Mesh vertex " + std::to_string(i) + " contains a non-finite UV channel " + std::to_string(uv) + ".",
                        std::nullopt});
                }
            }
        }

        for (std::size_t i = 0;
            i < indices.size();
            ++i)
        {
            if (indices[i] >= vertices.size())
            {
                return core::Result<StaticMesh>::failure({
                    core::ErrorCode::InvalidData,
                    "Mesh index " +
                        std::to_string(i) +
                        " references an invalid vertex.",
                    std::nullopt
                    });
            }
        }

        const auto bounds =
            calculateBoundingBox(vertices);

        return StaticMesh{
                std::move(vertices),
                std::move(indices),
                bounds
            }.withSections(std::move(sections));
    }

    core::Result<StaticMesh> StaticMesh::withSections(std::vector<MeshSection> sections) &&
    {
        using Result = core::Result<StaticMesh>;
        // Validate geometry section ranges.
        for (std::size_t i = 0;
            i < sections.size();
            ++i)
        {
            const auto& section = sections[i];

            if (!section.isTriangleAligned())
            {
                return Result::failure(
                    {
                        core::ErrorCode::InvalidData,

                        "Mesh section " +
                            std::to_string(i) +
                            " is not triangle aligned",

                        std::nullopt
                    });
            }

            if (!section.isWithin(indexCount()))
            {
                return Result::failure(
                    {
                        core::ErrorCode::OutOfBounds,

                        "Mesh section " +
                            std::to_string(i) +
                            " exceeds mesh index buffer",

                        std::nullopt
                    });
            }
        }

        m_sections = std::move(sections);
        return Result::success(std::move(*this));
    }

    std::span<const MeshSection> StaticMesh::sections() const & noexcept
    {
        return m_sections;
    }

    std::span<const MeshVertex>
        StaticMesh::vertices() const & noexcept
    {
        return m_vertices;
    }

    std::span<const std::uint32_t>
        StaticMesh::indices() const & noexcept
    {
        return m_indices;
    }

    std::size_t
        StaticMesh::vertexCount() const noexcept
    {
        return m_vertices.size();
    }

    std::size_t
        StaticMesh::indexCount() const noexcept
    {
        return m_indices.size();
    }

    std::size_t
        StaticMesh::triangleCount() const noexcept
    {
        return m_indices.size() / 3;
    }

    bool StaticMesh::empty() const noexcept
    {
        return m_vertices.empty();
    }

    const math::BoundingBox&
        StaticMesh::boundingBox() const & noexcept
    {
        return m_boundingBox;
    }
}