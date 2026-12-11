#pragma once

#include <cstddef>
#include <span>
#include <string>
#include <vector>

#include "wow/core/Result.h"
#include "wow/assets/StaticMesh.h"
#include "wow/assets/MeshSection.h"
#include "wow/assets/RenderBatch.h"
#include "wow/assets/RenderBatchDraft.h"

namespace wow::assets
{
    class ModelAsset
    {
    public:
        // Borrowed views/references require a live lvalue owner. Assignment,
        // move and destruction invalidate the borrowing contract. Copies own
        // independent storage; moved-from objects may be destroyed or assigned.
        [[nodiscard]]
        static core::Result<ModelAsset> create(
            std::string name,
            StaticMesh mesh,
            std::vector<RenderBatch> renderBatches,
            std::vector<Material> materials);

        [[nodiscard]]
        static core::Result<ModelAsset> createFromDrafts(
            std::string name, StaticMesh mesh,
            std::vector<RenderBatchDraft> drafts);

        [[nodiscard]]
        std::span<const Material> materials() const & noexcept;
        std::span<const Material> materials() const && = delete;

        [[nodiscard]]
        const std::string& name() const & noexcept;
        const std::string& name() const && = delete;

        [[nodiscard]]
        const StaticMesh& mesh() const & noexcept;
        const StaticMesh& mesh() const && = delete;

        [[nodiscard]]
        std::span<const MeshSection> sections() const & noexcept;
        std::span<const MeshSection> sections() const && = delete;

        [[nodiscard]]
        std::span<const RenderBatch> renderBatches() const & noexcept;
        std::span<const RenderBatch> renderBatches() const && = delete;

        [[nodiscard]]
        std::size_t vertexCount() const noexcept;

        [[nodiscard]]
        std::size_t indexCount() const noexcept;

        [[nodiscard]]
        std::size_t triangleCount() const noexcept;

        [[nodiscard]]
        std::size_t sectionCount() const noexcept;

        [[nodiscard]]
        std::size_t renderBatchCount() const noexcept;

        [[nodiscard]]
        std::size_t textureBindingCount() const noexcept;

        [[nodiscard]]
        bool empty() const noexcept;

        [[nodiscard]]
        const math::BoundingBox& boundingBox() const & noexcept;
        const math::BoundingBox& boundingBox() const && = delete;

    private:
        ModelAsset(
            std::string name,
            StaticMesh mesh,
            std::vector<RenderBatch> renderBatches,
            std::vector<Material> materials);

        std::string m_name;
        StaticMesh m_mesh;

        std::vector<RenderBatch> m_renderBatches;
        std::vector<Material> m_materials;
    };
}