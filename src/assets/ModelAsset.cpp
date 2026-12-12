#include "wow/assets/ModelAsset.h"

#include <optional>
#include <string>
#include <utility>

#include "wow/core/Error.h"

namespace wow::assets
{
    ModelAsset::ModelAsset(
        std::string name,
        StaticMesh mesh,
        std::vector<RenderBatch> renderBatches,
        std::vector<Material> materials)
        : m_name(std::move(name)),
        m_mesh(std::move(mesh)),
        m_renderBatches(std::move(renderBatches)),
        m_materials(std::move(materials))
    {
    }

    core::Result<ModelAsset> ModelAsset::create(
        std::string name,
        StaticMesh mesh,
        std::vector<RenderBatch> renderBatches,
        std::vector<Material> materials)
    {
        using Result = core::Result<ModelAsset>;

        // Validate rendering batch references.
        for (std::size_t i = 0;
            i < renderBatches.size();
            ++i)
        {
            const auto& batch = renderBatches[i];

            if (!batch.referencesValidMaterial(materials.size()))
            {
                return Result::failure({core::ErrorCode::OutOfBounds,
                    "Model render batch " + std::to_string(i) +
                    " references invalid material " + std::to_string(batch.materialIndex),
                    std::nullopt});
            }

            if (!batch.referencesValidSection(
                mesh.sections().size()))
            {
                return Result::failure(
                    {
                        core::ErrorCode::OutOfBounds,

                        "Model render batch " +
                            std::to_string(i) +
                            " references invalid mesh section " +
                            std::to_string(batch.sectionIndex),

                        std::nullopt
                    });
            }
        }

        return Result::success(
            ModelAsset(
                std::move(name),
                std::move(mesh),
                std::move(renderBatches), std::move(materials)));
    }

    core::Result<ModelAsset> ModelAsset::createFromDrafts(
        std::string name, StaticMesh mesh, std::vector<RenderBatchDraft> drafts)
    {
        std::vector<RenderBatch> batches;
        std::vector<Material> materials;
        batches.reserve(drafts.size());
        materials.reserve(drafts.size());
        for (auto& draft : drafts)
        {
            batches.push_back({draft.sectionIndex, materials.size(),
                draft.materialLayer, draft.renderingMetadataResolved});
            materials.push_back(std::move(draft.material));
        }
        return create(std::move(name), std::move(mesh), std::move(batches), std::move(materials));
    }

    std::span<const Material> ModelAsset::materials() const & noexcept
    {
        return m_materials;
    }

    const std::string&
        ModelAsset::name() const & noexcept
    {
        return m_name;
    }

    const StaticMesh&
        ModelAsset::mesh() const & noexcept
    {
        return m_mesh;
    }

    std::span<const MeshSection>
        ModelAsset::sections() const & noexcept
    {
        return m_mesh.sections();
    }

    std::span<const RenderBatch>
        ModelAsset::renderBatches() const & noexcept
    {
        return m_renderBatches;
    }

    std::size_t
        ModelAsset::vertexCount() const noexcept
    {
        return m_mesh.vertexCount();
    }

    std::size_t
        ModelAsset::indexCount() const noexcept
    {
        return m_mesh.indexCount();
    }

    std::size_t
        ModelAsset::triangleCount() const noexcept
    {
        return m_mesh.triangleCount();
    }

    std::size_t
        ModelAsset::sectionCount() const noexcept
    {
        return m_mesh.sections().size();
    }

    std::size_t
        ModelAsset::renderBatchCount() const noexcept
    {
        return m_renderBatches.size();
    }

    std::size_t
        ModelAsset::textureBindingCount() const noexcept
    {
        std::size_t count = 0;

        for (const auto& batch : m_renderBatches)
        {
            count += m_materials[batch.materialIndex].textureBindingCount();
        }

        return count;
    }

    bool ModelAsset::empty() const noexcept
    {
        return m_mesh.empty();
    }

    const math::BoundingBox&
        ModelAsset::boundingBox() const & noexcept
    {
        return m_mesh.boundingBox();
    }
}