#include "wow/assembly/M2ModelAssembler.h"

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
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
        using Result = core::Result<ResolvedM2Model>;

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

    core::Result<ResolvedM2Model>
        M2ModelAssembler::assemble(
            const M2ModelAssemblyInput& input)
    {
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

        // 7. Extract generic rendering batches.
        std::vector<assets::RenderBatchDraft> batches;

        batches.reserve(resolvedBatches.size());

        for (const auto& resolved : resolvedBatches)
        {
            batches.push_back(resolved.batch);
        }

        // 8. Construct validated generic model.
        auto modelResult =
            assets::ModelAsset::createFromDrafts(
                input.model.header.name,
                std::move(mesh),
                std::move(batches));

        if (!modelResult)
        {
            return Result::failure(withContext(std::move(modelResult).error(), "Model asset creation"));
        }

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

                std::move(resolvedBatches)
            });
    }
}
