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
#include "wow/assembly/M2SectionAssembler.h"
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
                input.header.vertices.count,
                input.vertices.size());

            if (!result)
            {
                return result;
            }

            result = validateCount(
                "material",
                input.header.materials.count,
                input.materials.size());

            if (!result)
            {
                return result;
            }

            result = validateCount(
                "texture",
                input.header.textures.count,
                input.textures.size());

            if (!result)
            {
                return result;
            }

            result = validateCount(
                "texture lookup",
                input.header.textureLookup.count,
                input.textureLookup.size());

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

        // 2. Assemble static mesh.
        auto meshResult =
            M2MeshAssembler::assemble(
                input.vertices,
                input.topology);

        if (!meshResult)
        {
            return Result::failure(withContext(std::move(meshResult).error(), "M2 mesh assembly"));
        }

        auto mesh =
            std::move(meshResult).value();

        // 3. Assemble mesh sections.
        auto sectionResult =
            M2SectionAssembler::assemble(
                mesh,
                input.submeshes);

        if (!sectionResult)
        {
            return Result::failure(withContext(std::move(sectionResult).error(), "M2 section assembly"));
        }

        auto sections =
            std::move(sectionResult).value();

        auto sectionedMesh = std::move(mesh).withSections(std::move(sections));
        if (!sectionedMesh)
        {
            return Result::failure(withContext(std::move(sectionedMesh).error(), "M2 section assembly"));
        }
        mesh = std::move(sectionedMesh).value();

        // 4. Resolve model-level materials.
        std::vector<wow::rendering::m2::ResolvedM2Material> materials;

        materials.reserve(input.materials.size());

        for (const auto& material : input.materials)
        {
            materials.push_back(
                wow::rendering::m2::M2MaterialResolver::resolve(material));
        }

        // 5. Resolve model-level textures.
        auto textureResult =
            wow::rendering::m2::M2TextureResolver::resolveAll(
                input.textures,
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
                input.textureUnits,
                mesh.sections(),
                materials,
                input.textureLookup,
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
                input.header.name,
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

                input.header,

                std::vector<formats::m2::skin::SkinSubmesh>(
                    input.submeshes.begin(),
                    input.submeshes.end()),

                std::move(materials),

                std::move(textures),

                std::vector<std::uint16_t>(
                    input.textureLookup.begin(),
                    input.textureLookup.end()),

                std::vector<std::uint32_t>(
                    input.textureFileIds.begin(),
                    input.textureFileIds.end()),

                std::move(resolvedBatches)
            });
    }
}
