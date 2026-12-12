#include "wow/assembly/M2RenderBatchResolver.h"

#include <optional>
#include <string>
#include <utility>

#include "wow/core/Error.h"
#include "wow/rendering/m2/M2CommonShaderResolver.h"

#include "wow/rendering/m2/M2ShaderResolver.h"
#include "wow/rendering/m2/M2VertexCoordinateResolver.h"
#include "wow/rendering/m2/M2PixelShaderTraitsResolver.h"
#include "wow/assembly/M2TextureBindingResolver.h"

namespace wow::assembly
{
    core::Result<ResolvedM2RenderBatch>
        M2RenderBatchResolver::resolve(
            std::size_t nativeBatchIndex,
            const formats::m2::skin::SkinTextureUnit& textureUnit,
            std::span<const assets::MeshSection> sections,
            std::span<const wow::rendering::m2::ResolvedM2Material> materials,
            std::span<const std::uint16_t> textureLookup,
            std::span<const wow::rendering::m2::ResolvedM2Texture> textures)
    {
        using Result = core::Result<ResolvedM2RenderBatch>;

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

        ResolvedM2RenderBatch resolved;

        resolved.nativeBatchIndex =
            nativeBatchIndex;

        resolved.resolvedMaterial =
            materials[materialIndex];

        // Resolve batch-specific shader selection.
        resolved.shaderSelection =
            wow::rendering::m2::M2ShaderResolver::resolve(
                textureUnit.textureCount,
                textureUnit.shaderId);

        // Resolve vertex coordinate generation.
        resolved.coordinateLayout =
            wow::rendering::m2::M2VertexCoordinateResolver::resolve(
                resolved.shaderSelection.vertexShader);

        // Resolve pixel shader dependencies.
        resolved.pixelTraits =
            wow::rendering::m2::M2PixelShaderTraitsResolver::resolve(
                resolved.shaderSelection.pixelShader);

        // Resolve effective texture bindings.
        auto textureResult =
            M2TextureBindingResolver::resolve(
                textureUnit,
                textureLookup,
                textures,
                resolved.resolvedMaterial.state,
                resolved.coordinateLayout,
                resolved.pixelTraits);

        if (!textureResult)
        {
            return Result::failure(withContext(std::move(textureResult).error(), std::string{ "M2 rendering batch " } + std::to_string(nativeBatchIndex)));
        }

        resolved.textureResolution = std::move(textureResult).value();

        resolved.batch.material.shader = wow::rendering::m2::M2CommonShaderResolver::resolve(
            resolved.shaderSelection, resolved.coordinateLayout, resolved.pixelTraits);

        // Construct engine-independent representation.
        resolved.batch.sectionIndex = textureUnit.skinSectionIndex;
        resolved.batch.material.state = resolved.resolvedMaterial.state;
        resolved.batch.material.textureBindings.reserve( resolved.textureResolution.bindingCount());

        for (const auto& binding : resolved.textureResolution.bindings)
        {
            resolved.batch.material.textureBindings.push_back(binding.binding);
        }

        return Result::success(std::move(resolved));
    }

    core::Result<std::vector<ResolvedM2RenderBatch>>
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
            std::vector<ResolvedM2RenderBatch>>;

        std::vector<ResolvedM2RenderBatch> batches;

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
