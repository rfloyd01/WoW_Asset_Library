#include "wow/assets/PreviewPolicy.h"
#include "wow/exporters/ObjMaterialMapper.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "wow/core/Error.h"

#include "wow/assets/BlendMode.h"
#include "wow/assets/RenderBatch.h"
#include "wow/assets/TextureBinding.h"
#include "wow/assets/TextureReference.h"
#include "wow/assets/TextureCoordinateBinding.h"
#include "wow/assets/TextureSamplerState.h"
#include "wow/resource_management/AssetResourceIndex.h"

namespace wow::exporters
{
    namespace
    {
        core::Error makeBatchError(
            std::size_t batchIndex,
            std::string_view message)
        {
            return core::Error
            {
                core::ErrorCode::UnsupportedFormat,

                "OBJ render batch " +
                    std::to_string(batchIndex) +
                    ": " +
                    std::string(message),

                std::nullopt
            };
        }

        core::Error makeSectionError(
            std::size_t sectionIndex,
            std::string_view message)
        {
            return core::Error
            {
                core::ErrorCode::UnsupportedFormat,

                "OBJ mesh section " +
                    std::to_string(sectionIndex) +
                    ": " +
                    std::string(message),

                std::nullopt
            };
        }

        bool isSupportedAddressMode(
            assets::TextureAddressMode mode) noexcept
        {
            return mode ==
                assets::TextureAddressMode::Clamp ||
                mode ==
                assets::TextureAddressMode::Repeat;
        }

        core::Result<void> validateSectionCoverage(
            const assets::ModelAsset& model)
        {
            const auto sections = model.sections();

            struct SectionRange
            {
                std::size_t sectionIndex;
                std::size_t firstIndex;
                std::size_t endIndex;
            };

            std::vector<SectionRange> ranges;

            ranges.reserve(sections.size());

            for (std::size_t i = 0;
                i < sections.size();
                ++i)
            {
                const auto& section = sections[i];

                if (section.empty())
                {
                    return core::Result<void>::failure(
                        makeSectionError(
                            i,
                            "Empty sections are not supported"));
                }

                const auto first =
                    static_cast<std::size_t>(
                        section.firstIndex);

                ranges.push_back(
                    SectionRange
                    {
                        i,
                        first,
                        first + section.indexCount
                    });
            }

            std::sort(
                ranges.begin(),
                ranges.end(),

                [](const SectionRange& lhs,
                    const SectionRange& rhs)
                {
                    return lhs.firstIndex <
                        rhs.firstIndex;
                });

            std::size_t expectedFirstIndex = 0;

            for (const auto& range : ranges)
            {
                if (range.firstIndex <
                    expectedFirstIndex)
                {
                    return core::Result<void>::failure(
                        makeSectionError(
                            range.sectionIndex,
                            "Overlapping section ranges"));
                }

                if (range.firstIndex >
                    expectedFirstIndex)
                {
                    return core::Result<void>::failure(
                        makeSectionError(
                            range.sectionIndex,
                            "Gap in section coverage"));
                }

                expectedFirstIndex = range.endIndex;
            }

            if (expectedFirstIndex != model.indexCount())
            {
                return core::Result<void>::failure(
                    core::Error
                    {
                        core::ErrorCode::UnsupportedFormat,
                        "OBJ mesh sections do not cover "
                        "the complete index buffer",
                        std::nullopt
                    });
            }

            return core::Result<void>::success();
        }

        core::Result<void> validateBatch(
            const assets::Material& material,
            std::size_t batchIndex)
        {

            if (material.state.blendMode !=
                assets::BlendMode::Opaque &&
                material.state.blendMode !=
                assets::BlendMode::Masked)
            {
                return core::Result<void>::failure(
                    makeBatchError(
                        batchIndex,
                        "Unsupported blend mode"));
            }

            if (!material.state.depthTest ||
                !material.state.depthWrite)
            {
                return core::Result<void>::failure(
                    makeBatchError(
                        batchIndex,
                        "Unsupported depth configuration"));
            }

            if (material.textureBindingCount() != 1)
            {
                return core::Result<void>::failure(
                    makeBatchError(
                        batchIndex,
                        "Exactly one texture binding "
                        "is required"));
            }

            const auto& binding =
                material.textureBindings.front();

            if (binding.slot != 0)
            {
                return core::Result<void>::failure(
                    makeBatchError(
                        batchIndex,
                        "Expected texture slot zero"));
            }

            if (!binding.hasTextureIdentity())
            {
                return core::Result<void>::failure(
                    makeBatchError(
                        batchIndex,
                        "Texture identity is unresolved"));
            }

            if (binding.coordinates.source !=
                assets::TextureCoordinateSource::UV0)
            {
                return core::Result<void>::failure(
                    makeBatchError(
                        batchIndex,
                        "Only UV0 coordinates are supported"));
            }

            if (!isSupportedAddressMode(
                binding.sampler.addressU) ||
                !isSupportedAddressMode(
                    binding.sampler.addressV))
            {
                return core::Result<void>::failure(
                    makeBatchError(
                        batchIndex,
                        "Unsupported texture address mode"));
            }

            if (!binding.diffuseUsage.rgb ||
                !assets::PreviewPolicy::effectiveUsage(material, binding).rgb)
            {
                return core::Result<void>::failure(
                    makeBatchError(
                        batchIndex,
                        "Expected diffuse RGB texture usage"));
            }

            if (binding.specularUsage.isUsed())
            {
                return core::Result<void>::failure(
                    makeBatchError(
                        batchIndex,
                        "Specular texture calculations "
                        "are not supported"));
            }

            if (material.state.blendMode == assets::BlendMode::Masked)
            {
                if (!binding.discardAlphaUsage.alpha ||
                    !assets::PreviewPolicy::effectiveUsage(material, binding).alpha)
                {
                    return core::Result<void>::failure(
                        makeBatchError(
                            batchIndex,
                            "Masked material requires "
                            "texture alpha usage"));
                }
            }
            else if (assets::PreviewPolicy::effectiveUsage(material, binding).alpha)
            {
                return core::Result<void>::failure(
                    makeBatchError(
                        batchIndex,
                        "Unsupported opaque alpha usage"));
            }

            return core::Result<void>::success();
        }


        core::Result<assets::TextureReference>
            canonicalTextureReference(
                const assets::TextureReference& reference,
                const resource_management::AssetResourceIndex* index)
        {
            using Result =
                core::Result<assets::TextureReference>;

            // Preserve existing numeric references and their
            // descriptive filenames.
            //
            // Without an index, filename-only references
            // retain their original identity.

            if (!index || reference.hasFileDataId())
            {
                return Result::success(reference);
            }

            auto canonical =
                index->canonicalIdentity(
                    reference.identity(index->dataset()));

            if (!canonical)
            {
                return Result::failure(
                    std::move(canonical).error());
            }

            auto resolved = reference;

            resolved.fileDataId =
                canonical.value().fileDataId;

            return Result::success(
                std::move(resolved));
        }


        bool sameTextureIdentity(
            const assets::TextureReference& lhs,
            const assets::TextureReference& rhs) noexcept
        {
            return assets::sameResourceKey(lhs.fileDataId, lhs.filename, rhs.fileDataId, rhs.filename);
        }

        std::string makeTexturePath(
            const assets::TextureReference& reference,
            std::size_t resourceIndex)
        {
            if (reference.hasFileDataId())
            {
                return "textures/" +
                    std::to_string(
                        *reference.fileDataId) +
                    ".tga";
            }

            return "textures/legacy_" +
                std::to_string(resourceIndex) +
                ".tga";
        }

        std::size_t findOrAddTexture(
            formats::obj::ObjMaterialMapping& mapping,
            const assets::TextureReference& reference)
        {
            for (std::size_t i = 0;
                i < mapping.textures.size();
                ++i)
            {
                if (sameTextureIdentity(
                    mapping.textures[i].reference,
                    reference))
                {
                    return i;
                }
            }

            const auto resourceIndex =
                mapping.textures.size();

            mapping.textures.push_back(
                formats::obj::ObjTextureResource
                {
                    reference,

                    makeTexturePath(
                        reference,
                        resourceIndex)
                });

            return resourceIndex;
        }
    }

    core::Result<formats::obj::ObjMaterialMapping>
        ObjMaterialMapper::map(
            const assets::ModelAsset& model,
            const resource_management::AssetResourceIndex* index)
    {
        auto coverageResult =
            validateSectionCoverage(model);

        if (!coverageResult)
        {
            return core::Result<
                formats::obj::ObjMaterialMapping>::failure(
                    std::move(coverageResult).error());
        }

        const auto sections = model.sections();

        const auto batches = model.renderBatches();

        std::vector<std::optional<std::size_t>>
            sectionBatches(sections.size());

        for (std::size_t i = 0;
            i < batches.size();
            ++i)
        {
            const auto& batch = batches[i];

            const auto sectionIndex =
                batch.sectionIndex;

            if (sectionIndex >= sections.size())
            {
                return core::Result<
                    formats::obj::ObjMaterialMapping>::failure(
                        makeBatchError(
                            i,
                            "Invalid section reference"));
            }

            if (sectionBatches[sectionIndex]
                .has_value())
            {
                return core::Result<
                    formats::obj::ObjMaterialMapping>::failure(
                        makeSectionError(
                            sectionIndex,
                            "Multiple render batches "
                            "are not supported"));
            }

            auto batchResult =
                validateBatch(model.materials()[batch.materialIndex], i);

            if (!batchResult)
            {
                return core::Result<
                    formats::obj::ObjMaterialMapping>::failure(
                        std::move(batchResult).error());
            }

            sectionBatches[sectionIndex] = i;
        }

        for (std::size_t i = 0;
            i < sectionBatches.size();
            ++i)
        {
            if (!sectionBatches[i].has_value())
            {
                return core::Result<
                    formats::obj::ObjMaterialMapping>::failure(
                        makeSectionError(
                            i,
                            "Section has no render batch"));
            }
        }

        formats::obj::ObjMaterialMapping mapping;

        mapping.materials.reserve(
            sections.size());

        mapping.textures.reserve(
            sections.size());

        mapping.sectionAssignments.reserve(
            sections.size());

        for (std::size_t sectionIndex = 0;
            sectionIndex < sections.size();
            ++sectionIndex)
        {
            const auto batchIndex =
                *sectionBatches[sectionIndex];

            const auto& batch = batches[batchIndex];

            const auto& binding = model.materials()[batch.materialIndex].textureBindings.front();

            auto reference =
                canonicalTextureReference(
                    binding.reference,
                    index);

            if (!reference)
            {
                return core::Result<
                    formats::obj::ObjMaterialMapping>::failure(
                        std::move(reference).error());
            }

            const auto textureIndex =
                findOrAddTexture(
                    mapping,
                    reference.value());


            const auto materialIndex =
                mapping.materials.size();

            formats::obj::ObjMaterial material;

            material.name =
                "material_" +
                std::to_string(materialIndex);

            material.state = model.materials()[batch.materialIndex].state;

            material.diffuseTextureIndex = textureIndex;

            material.useTextureAlpha = (model.materials()[batch.materialIndex].state.blendMode == assets::BlendMode::Masked);

            material.sampler = binding.sampler;

            material.coordinates = binding.coordinates;

            mapping.materials.push_back(std::move(material));

            mapping.sectionAssignments.push_back(
                formats::obj::ObjSectionAssignment
                {
                    static_cast<std::uint32_t>(
                        sectionIndex),

                    materialIndex
                });
        }

        return core::Result<formats::obj::ObjMaterialMapping>::success(std::move(mapping));
    }
}