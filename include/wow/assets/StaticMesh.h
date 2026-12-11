#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

#include "wow/core/Result.h"
#include "wow/assets/MeshVertex.h"
#include "wow/assets/MeshSection.h"
#include "wow/math/BoundingBox.h"

namespace wow::assets
{
    class StaticMesh
    {
    public:
        [[nodiscard]]
        static core::Result<StaticMesh> create(
            std::vector<MeshVertex> vertices,
            std::vector<std::uint32_t> indices,
            std::vector<MeshSection> sections = {});

        // Consume validated geometry without copying its buffers.
        [[nodiscard]]
        core::Result<StaticMesh> withSections(std::vector<MeshSection> sections) &&;

        [[nodiscard]]
        std::span<const MeshSection> sections() const noexcept;

        [[nodiscard]]
        std::span<const MeshVertex>
            vertices() const noexcept;

        [[nodiscard]]
        std::span<const std::uint32_t>
            indices() const noexcept;

        [[nodiscard]]
        std::size_t vertexCount() const noexcept;

        [[nodiscard]]
        std::size_t indexCount() const noexcept;

        [[nodiscard]]
        std::size_t triangleCount() const noexcept;

        [[nodiscard]]
        bool empty() const noexcept;

        [[nodiscard]]
        const math::BoundingBox&
            boundingBox() const noexcept;

    private:
        StaticMesh(
            std::vector<MeshVertex> vertices,
            std::vector<std::uint32_t> indices,
            math::BoundingBox boundingBox);

        std::vector<MeshVertex> m_vertices;

        std::vector<std::uint32_t> m_indices;

        math::BoundingBox m_boundingBox;
        std::vector<MeshSection> m_sections;
    };
}