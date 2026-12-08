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
        std::vector<MeshSection> sections,
        std::vector<RenderBatch> renderBatches)
        : m_name(std::move(name)),
        m_mesh(std::move(mesh)),
        m_sections(std::move(sections)),
        m_renderBatches(std::move(renderBatches))
    {
    }

    core::Result<ModelAsset> ModelAsset::create(
        std::string name,
        StaticMesh mesh,
        std::vector<MeshSection> sections,
        std::vector<RenderBatch> renderBatches)
    {
        using Result = core::Result<ModelAsset>;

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

                        "Model mesh section " +
                            std::to_string(i) +
                            " is not triangle aligned",

                        std::nullopt
                    });
            }

            if (!section.isWithin(mesh.indexCount()))
            {
                return Result::failure(
                    {
                        core::ErrorCode::OutOfBounds,

                        "Model mesh section " +
                            std::to_string(i) +
                            " exceeds mesh index buffer",

                        std::nullopt
                    });
            }
        }

        // Validate rendering batch references.
        for (std::size_t i = 0;
            i < renderBatches.size();
            ++i)
        {
            const auto& batch = renderBatches[i];

            if (!batch.referencesValidSection(
                sections.size()))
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
                std::move(sections),
                std::move(renderBatches)));
    }

    const std::string&
        ModelAsset::name() const noexcept
    {
        return m_name;
    }

    const StaticMesh&
        ModelAsset::mesh() const noexcept
    {
        return m_mesh;
    }

    std::span<const MeshSection>
        ModelAsset::sections() const noexcept
    {
        return m_sections;
    }

    std::span<const RenderBatch>
        ModelAsset::renderBatches() const noexcept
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
        return m_sections.size();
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
            count += batch.textureBindingCount();
        }

        return count;
    }

    bool ModelAsset::empty() const noexcept
    {
        return m_mesh.empty();
    }

    const math::BoundingBox&
        ModelAsset::boundingBox() const noexcept
    {
        return m_mesh.boundingBox();
    }
}