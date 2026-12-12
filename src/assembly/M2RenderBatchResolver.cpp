#include "wow/assembly/M2RenderBatchResolver.h"

#include <optional>
#include <string>
#include <utility>

#include "wow/core/Error.h"
#include "wow/rendering/m2/M2CommonMaterialResolver.h"

namespace wow::assembly
{
    core::Result<M2RenderBatchDraft>
        M2RenderBatchResolver::resolve(
            std::size_t nativeBatchIndex,
            const formats::m2::skin::SkinTextureUnit& textureUnit,
            std::span<const assets::MeshSection> sections,
            std::span<const wow::rendering::m2::ResolvedM2Material> materials,
            std::span<const std::uint16_t> textureLookup,
            std::span<const wow::rendering::m2::ResolvedM2Texture> textures)
    {
        using Result = core::Result<M2RenderBatchDraft>;

        const std::size_t sectionIndex = textureUnit.skinSectionIndex;
        const std::size_t materialIndex = textureUnit.materialIndex;

        // Validate native section reference.
        if (sectionIndex >= sections.size())
        {
            return Result::failure(
                {
                    core::ErrorCode::OutOfBounds,

                    "M2 rendering batch " +
                        std::to_string(nativeBatchIndex) +
                        " references invalid mesh section " +
                        std::to_string(sectionIndex),

                    std::nullopt
                });
        }

        // Validate native material reference.
        if (materialIndex >= materials.size())
        {
            return Result::failure(
                {
                    core::ErrorCode::OutOfBounds,

                    "M2 rendering batch " +
                        std::to_string(nativeBatchIndex) +
                        " references invalid material " +
                        std::to_string(materialIndex),

                    std::nullopt
                });
        }

        M2RenderBatchDraft resolved;

        resolved.nativeBatchIndex =
            nativeBatchIndex;

        resolved.resolvedMaterial =
            materials[materialIndex];

        auto materialResult = rendering::m2::M2CommonMaterialResolver::resolveBatch(
            textureUnit, textureLookup, textures, resolved.resolvedMaterial.state);
        if (!materialResult)
            return Result::failure(withContext(std::move(materialResult).error(),
                std::string{"M2 rendering batch "} + std::to_string(nativeBatchIndex)));
        auto material = std::move(materialResult).value();
        resolved.shaderSelection = material.shaderSelection;
        resolved.coordinateLayout = material.coordinateLayout;
        resolved.pixelTraits = material.pixelTraits;
        resolved.textureResolution = std::move(material.textureResolution);
        resolved.batch = {textureUnit.skinSectionIndex, std::move(material.material),
            textureUnit.materialLayer, resolved.hasResolvedRenderingMetadata()};

        return Result::success(std::move(resolved));
    }

    core::Result<std::vector<M2RenderBatchDraft>>
        M2RenderBatchResolver::resolveAll(
            std::span<const formats::m2::skin::SkinTextureUnit>
            textureUnits,
            std::span<const assets::MeshSection> sections,
            std::span<const wow::rendering::m2::ResolvedM2Material> materials,
            std::span<const std::uint16_t> textureLookup,
            std::span<const wow::rendering::m2::ResolvedM2Texture> textures)
    {
        using Result =
            core::Result<
            std::vector<M2RenderBatchDraft>>;

        std::vector<M2RenderBatchDraft> batches;

        batches.reserve(textureUnits.size());

        for (std::size_t i = 0;
            i < textureUnits.size();
            ++i)
        {
            auto batchResult =
                resolve(
                    i,
                    textureUnits[i],
                    sections,
                    materials,
                    textureLookup,
                    textures);

            if (!batchResult)
            {
                return Result::failure(std::move(batchResult).error());
            }

            batches.push_back(std::move(batchResult).value());
        }

        return Result::success(std::move(batches));
    }
}
