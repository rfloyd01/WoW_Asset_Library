#include "wow/assembly/M2ModelAssembler.h"

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <type_traits>
#include <vector>

#include "wow/core/Error.h"

#include "wow/assets/ModelAsset.h"
#include "wow/assets/RenderBatch.h"

#include "wow/assembly/M2MeshAssembler.h"
#include "wow/rendering/m2/M2MaterialResolver.h"
#include "wow/rendering/m2/M2TextureResolver.h"
#include "wow/assembly/M2RenderBatchResolver.h"

namespace wow::assembly
{
    namespace
    {

        core::Result<void> validateCount(
            std::string_view name,
            std::size_t expected,
            std::size_t actual)
        {
            if (expected != actual)
            {
                return core::Result<void>::failure(
                    {
                        core::ErrorCode::InvalidData,

                        "M2 " +
                            std::string(name) +
                            " count mismatch: expected " +
                            std::to_string(expected) +
                            ", received " +
                            std::to_string(actual),

                        std::nullopt
                    });
            }

            return core::Result<void>::success();
        }

        core::Result<void> validateInput(
            const M2ModelAssemblyInput& input)
        {
            auto result = validateCount(
                "vertex",
                input.model.header.vertices.count,
                input.model.vertices.size());

            if (!result)
            {
                return result;
            }

            result = validateCount(
                "material",
                input.model.header.materials.count,
                input.model.materials.size());

            if (!result)
            {
                return result;
            }

            result = validateCount(
                "texture",
                input.model.header.textures.count,
                input.model.textures.size());

            if (!result)
            {
                return result;
            }

            result = validateCount(
                "texture lookup",
                input.model.header.textureLookup.count,
                input.model.textureLookup.size());

            if (!result)
            {
                return result;
            }

            return core::Result<void>::success();
        }
    }

    template<bool RetainDiagnostics>
    static auto assembleImpl(const M2ModelAssemblyInput& input)
        -> core::Result<std::conditional_t<RetainDiagnostics, ResolvedM2Model, assets::ModelAsset>>
    {
        using Result = core::Result<std::conditional_t<RetainDiagnostics, ResolvedM2Model, assets::ModelAsset>>;
        // 1. Validate parsed input.
        auto validationResult =
            validateInput(input);

        if (!validationResult)
        {
            return Result::failure(
                std::move(validationResult).error());
        }

        // Reconstruct complete geometry before interpreting rendering records.
        auto meshResult = M2MeshAssembler::assembleSectioned(
            input.model.vertices, input.skin.topology, input.skin.submeshes);
        if (!meshResult)
            return Result::failure(std::move(meshResult).error());
        auto mesh = std::move(meshResult).value();

        // 4. Resolve model-level materials.
        std::vector<wow::rendering::m2::ResolvedM2Material> materials;

        materials.reserve(input.model.materials.size());

        for (const auto& material : input.model.materials)
        {
            materials.push_back(
                wow::rendering::m2::M2MaterialResolver::resolve(material));
        }

        // 5. Resolve model-level textures.
        auto textureResult =
            wow::rendering::m2::M2TextureResolver::resolveAll(
                input.model.textures,
                input.textureFileIds);

        if (!textureResult)
        {
            return Result::failure(withContext(std::move(textureResult).error(), "M2 texture resolution"));
        }

        auto textures =
            std::move(textureResult).value();

        // 6. Resolve rendering batches.
        auto batchResult =
            M2RenderBatchResolver::resolveAll(
                input.skin.textureUnits,
                mesh.sections(),
                materials,
                input.model.textureLookup,
                textures);

        if (!batchResult)
        {
            return Result::failure(withContext(std::move(batchResult).error(), "M2 render batch resolution"));
        }

        auto resolvedBatches =
            std::move(batchResult).value();

        // Share only identical representations with matching native safeguards.
        // First occurrence determines the table index; batches remain independent.
        std::vector<assets::RenderBatch> batches;
        std::vector<assets::Material> commonMaterials;
        std::vector<std::size_t> representatives;
        batches.reserve(resolvedBatches.size());
        commonMaterials.reserve(resolvedBatches.size());
        representatives.reserve(resolvedBatches.size());
        for (std::size_t i = 0; i < resolvedBatches.size(); ++i)
        {
            auto& current = resolvedBatches[i];
            auto index = commonMaterials.size();
            if (current.hasResolvedRenderingMetadata() && current.batch.material.shader.provenance)
            {
                for (std::size_t j = 0; j < representatives.size(); ++j)
                {
                    const auto& prior = resolvedBatches[representatives[j]];
                    if (!prior.hasResolvedRenderingMetadata() ||
                        current.batch.material != commonMaterials[j] ||
                        current.resolvedMaterial != prior.resolvedMaterial ||
                        current.textureResolution.bindings != prior.textureResolution.bindings)
                        continue;
                    // Retain unknown native distinctions, ignoring only section and
                    // native material index (the native material record is equal).
                    auto unit = current.nativeTextureUnit();
                    unit.skinSectionIndex = prior.nativeTextureUnit().skinSectionIndex;
                    unit.materialIndex = prior.nativeMaterialIndex();
                    if (unit == prior.nativeTextureUnit())
                    {
                        index = j;
                        break;
                    }
                }
            }
            if (index == commonMaterials.size())
            {
                commonMaterials.push_back(std::move(current.batch.material));
                representatives.push_back(i);
            }
            batches.push_back({current.batch.sectionIndex, index,
                current.batch.materialLayer, current.batch.renderingMetadataResolved});
        }

        auto modelResult = assets::ModelAsset::create(input.model.header.name,
            std::move(mesh), std::move(batches), std::move(commonMaterials));

        if (!modelResult)
        {
            return Result::failure(withContext(std::move(modelResult).error(), "Model asset creation"));
        }

        if constexpr (!RetainDiagnostics)
        {
            return Result::success(std::move(modelResult).value());
        }
        else
        {
            std::vector<ResolvedM2RenderBatch> diagnostics;
            diagnostics.reserve(resolvedBatches.size());
            for (auto& draft : resolvedBatches)
                diagnostics.push_back(std::move(static_cast<ResolvedM2RenderBatch&>(draft)));

            // 9. Construct independently owned output.
            return Result::success(
                ResolvedM2Model
                {
                    std::move(modelResult).value(),

                    input.model.header,

                    std::vector<formats::m2::skin::SkinSubmesh>(
                        input.skin.submeshes.begin(),
                        input.skin.submeshes.end()),

                    std::move(materials),

                    std::move(textures),

                    std::vector<std::uint16_t>(
                        input.model.textureLookup.begin(),
                        input.model.textureLookup.end()),

                    std::vector<std::uint32_t>(
                        input.textureFileIds.begin(),
                        input.textureFileIds.end()),

                    std::move(diagnostics)
                });
        }
    }

    core::Result<ResolvedM2Model> M2ModelAssembler::assemble(const M2ModelAssemblyInput& input)
    {
        return assembleImpl<true>(input);
    }

    core::Result<assets::ModelAsset> M2ModelAssembler::assembleAsset(const M2ModelAssemblyInput& input)
    {
        return assembleImpl<false>(input);
    }
}
