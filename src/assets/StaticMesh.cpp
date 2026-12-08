#include "wow/assets/StaticMesh.h"

#include <algorithm>
#include <cmath>
#include <string>
#include <utility>

#include "wow/core/Error.h"

namespace wow::assets
{
    namespace
    {
        bool isFinite(const math::Vector3& value)
        {
            return std::isfinite(value.x) &&
                std::isfinite(value.y) &&
                std::isfinite(value.z);
        }

        math::BoundingBox calculateBoundingBox(
            std::span<const MeshVertex> vertices)
        {
            if (vertices.empty())
            {
                return {};
            }

            math::BoundingBox bounds;

            bounds.min = vertices.front().position;
            bounds.max = vertices.front().position;

            for (const auto& vertex : vertices)
            {
                const auto& p = vertex.position;

                bounds.min.x =
                    std::min(bounds.min.x, p.x);

                bounds.min.y =
                    std::min(bounds.min.y, p.y);

                bounds.min.z =
                    std::min(bounds.min.z, p.z);

                bounds.max.x =
                    std::max(bounds.max.x, p.x);

                bounds.max.y =
                    std::max(bounds.max.y, p.y);

                bounds.max.z =
                    std::max(bounds.max.z, p.z);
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
        std::vector<std::uint32_t> indices)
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
            if (!isFinite(vertices[i].position))
            {
                return core::Result<StaticMesh>::failure({
                    core::ErrorCode::InvalidData,
                    "Mesh vertex " +
                        std::to_string(i) +
                        " contains a non-finite position.",
                    std::nullopt
                    });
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

        return core::Result<StaticMesh>::success(
            StaticMesh{
                std::move(vertices),
                std::move(indices),
                bounds
            });
    }

    std::span<const MeshVertex>
        StaticMesh::vertices() const noexcept
    {
        return m_vertices;
    }

    std::span<const std::uint32_t>
        StaticMesh::indices() const noexcept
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
        StaticMesh::boundingBox() const noexcept
    {
        return m_boundingBox;
    }
}