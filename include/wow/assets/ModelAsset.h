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
        std::span<const Material> materials() const noexcept;

        [[nodiscard]]
        const std::string& name() const noexcept;

        [[nodiscard]]
        const StaticMesh& mesh() const noexcept;

        [[nodiscard]]
        std::span<const MeshSection> sections() const noexcept;

        [[nodiscard]]
        std::span<const RenderBatch> renderBatches() const noexcept;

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
        const math::BoundingBox& boundingBox() const noexcept;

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