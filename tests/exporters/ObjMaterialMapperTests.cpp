#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "wow/core/Error.h"

#include "wow/assets/ModelAsset.h"
#include "wow/assets/StaticMesh.h"
#include "wow/assets/MeshVertex.h"
#include "wow/assets/MeshSection.h"
#include "wow/assets/RenderBatchDraft.h"
#include "wow/assets/BlendMode.h"
#include "wow/assets/TextureBinding.h"
#include "wow/assets/TextureSamplerState.h"
#include "wow/assets/TextureCoordinateBinding.h"
#include "wow/exporters/ObjMaterialMapper.h"
#include "wow/resource_management/AssetResourceIndex.h"

namespace wow::exporters
{
    namespace
    {
        assets::TextureBinding makeBinding(
            std::uint32_t fileDataId,
            bool masked = false)
        {
            assets::TextureBinding binding;

            binding.slot = 0;

            binding.reference.fileDataId =
                fileDataId;

            binding.coordinates.source =
                assets::TextureCoordinateSource::UV0;

            binding.coordinates.transformSlot =
                assets::TextureTransformSlot::First;

            binding.diffuseUsage.rgb = true;

            binding.discardAlphaUsage.alpha =
                masked;



            return binding;
        }

        assets::RenderBatchDraft makeBatch(
            std::uint32_t sectionIndex,
            std::uint32_t fileDataId,
            bool masked = false)
        {
            assets::RenderBatchDraft batch;

            batch.sectionIndex = sectionIndex;

            batch.material.state.blendMode =
                masked
                ? assets::BlendMode::Masked
                : assets::BlendMode::Opaque;

            batch.material.state.twoSided = masked;
            batch.material.shader.canDiscard = masked;

            batch.material.textureBindings.push_back(
                makeBinding(fileDataId, masked));

            return batch;
        }

        core::Result<assets::ModelAsset> makeModel(
            std::vector<assets::MeshSection> sections,
            std::vector<assets::RenderBatchDraft> batches)
        {
            std::vector<assets::MeshVertex> vertices(4);

            vertices[0].position = { 0, 0, 0 };
            vertices[1].position = { 1, 0, 0 };
            vertices[2].position = { 1, 1, 0 };
            vertices[3].position = { 0, 1, 0 };

            std::vector<std::uint32_t> indices
            {
                0, 1, 2,
                0, 2, 3
            };

            auto meshResult =
                assets::StaticMesh::create(
                    std::move(vertices),
                    std::move(indices), sections);

            if (!meshResult)
            {
                return core::Result<
                    assets::ModelAsset>::failure(
                        meshResult.error());
            }

            return assets::ModelAsset::createFromDrafts(
                "TestModel",
                std::move(meshResult).value(),
                std::move(batches));
        }

        core::Result<assets::ModelAsset>
            makeSingleBatchModel(
                assets::RenderBatchDraft batch)
        {
            return makeModel(
                { { 0, 6 } },
                { std::move(batch) });
        }
    }

    TEST(ObjMaterialMapperTests, MapsOpaqueMaterial)
    {
        auto model = makeSingleBatchModel(
            makeBatch(0, 100));

        ASSERT_TRUE(model);

        const auto result =
            ObjMaterialMapper::map(model.value());

        ASSERT_TRUE(result);

        const auto& mapping = result.value();

        ASSERT_EQ(mapping.materialCount(), 1u);
        ASSERT_EQ(mapping.textureCount(), 1u);
        ASSERT_EQ(mapping.sectionAssignmentCount(), 1u);

        const auto& material = mapping.materials[0];

        EXPECT_EQ(material.name, "material_0");

        EXPECT_EQ(
            material.state.blendMode,
            assets::BlendMode::Opaque);

        EXPECT_EQ(material.diffuseTextureIndex, 0u);

        EXPECT_FALSE(material.useTextureAlpha);
        EXPECT_FALSE(material.isMasked());
        EXPECT_FALSE(mapping.empty());
    }

    TEST(ObjMaterialMapperTests, MapsMaskedMaterial)
    {
        auto model = makeSingleBatchModel(
            makeBatch(0, 100, true));

        ASSERT_TRUE(model);

        const auto result =
            ObjMaterialMapper::map(model.value());

        ASSERT_TRUE(result);

        const auto& material =
            result.value().materials[0];

        EXPECT_TRUE(material.isMasked());
        EXPECT_TRUE(material.useTextureAlpha);
        EXPECT_TRUE(material.state.twoSided);
    }

    TEST(ObjMaterialMapperTests, GeneratesFileDataIdPath)
    {
        auto model = makeSingleBatchModel(
            makeBatch(0, 201609));

        ASSERT_TRUE(model);

        const auto result =
            ObjMaterialMapper::map(model.value());

        ASSERT_TRUE(result);

        const auto& texture =
            result.value().textures[0];

        EXPECT_EQ(
            texture.reference.fileDataId,
            std::optional<std::uint32_t>{ 201609 });

        EXPECT_EQ(
            texture.relativePath,
            "textures/201609.tga");
    }

    TEST(ObjMaterialMapperTests, PreservesSamplerState)
    {
        auto batch = makeBatch(0, 100);

        batch.material.textureBindings[0].sampler.addressU =
            assets::TextureAddressMode::Repeat;

        batch.material.textureBindings[0].sampler.addressV =
            assets::TextureAddressMode::Clamp;

        auto model =
            makeSingleBatchModel(batch);

        ASSERT_TRUE(model);

        const auto result =
            ObjMaterialMapper::map(model.value());

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value().materials[0].sampler, batch.material.textureBindings[0].sampler);
    }

    TEST(ObjMaterialMapperTests, PreservesCoordinates)
    {
        const auto batch = makeBatch(0, 100);

        auto model =
            makeSingleBatchModel(batch);

        ASSERT_TRUE(model);

        const auto result =
            ObjMaterialMapper::map(model.value());

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value().materials[0].coordinates, batch.material.textureBindings[0].coordinates);
    }

    TEST(ObjMaterialMapperTests, PreservesMaterialState)
    {
        auto batch = makeBatch(0, 100, true);

        batch.material.state.unlit = true;

        auto model =
            makeSingleBatchModel(batch);

        ASSERT_TRUE(model);

        const auto result =
            ObjMaterialMapper::map(model.value());

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value().materials[0].state,
            batch.material.state);
    }

    TEST(ObjMaterialMapperTests, CreatesSectionAssignment)
    {
        auto model = makeSingleBatchModel(
            makeBatch(0, 100));

        ASSERT_TRUE(model);

        const auto result =
            ObjMaterialMapper::map(model.value());

        ASSERT_TRUE(result);

        const auto& assignment =
            result.value().sectionAssignments[0];

        EXPECT_EQ(assignment.sectionIndex, 0u);
        EXPECT_EQ(assignment.materialIndex, 0u);
    }

    TEST(ObjMaterialMapperTests, DeduplicatesSharedTexture)
    {
        auto model = makeModel(
            { { 0, 3 }, { 3, 3 } },
            {
                makeBatch(0, 100),
                makeBatch(1, 100, true)
            });

            ASSERT_TRUE(model);

            const auto result =
                ObjMaterialMapper::map(model.value());

            ASSERT_TRUE(result);

            const auto& mapping = result.value();

            ASSERT_EQ(mapping.materialCount(), 2u);
            ASSERT_EQ(mapping.textureCount(), 1u);

            EXPECT_EQ(
                mapping.materials[0].diffuseTextureIndex,
                0u);

            EXPECT_EQ(
                mapping.materials[1].diffuseTextureIndex,
                0u);

            EXPECT_FALSE(
                mapping.materials[0].useTextureAlpha);

            EXPECT_TRUE(
                mapping.materials[1].useTextureAlpha);
    }

    TEST(ObjMaterialMapperTests, KeepsDistinctTextures)
    {
        auto model = makeModel(
            { { 0, 3 }, { 3, 3 } },
            {
                makeBatch(0, 100),
                makeBatch(1, 200)
            });

            ASSERT_TRUE(model);

            const auto result =
                ObjMaterialMapper::map(model.value());

            ASSERT_TRUE(result);

            const auto& mapping = result.value();

            ASSERT_EQ(mapping.textureCount(), 2u);

            EXPECT_EQ(
                mapping.materials[0].diffuseTextureIndex,
                0u);

            EXPECT_EQ(
                mapping.materials[1].diffuseTextureIndex,
                1u);

            EXPECT_EQ(
                mapping.textures[0].relativePath,
                "textures/100.tga");

            EXPECT_EQ(
                mapping.textures[1].relativePath,
                "textures/200.tga");
    }

    TEST(ObjMaterialMapperTests, FileDataIdTakesPrecedence)
    {
        auto first = makeBatch(0, 100);
        auto second = makeBatch(1, 100);

        first.material.textureBindings[0].reference.filename =
            "first.blp";

        second.material.textureBindings[0].reference.filename =
            "second.blp";

        auto model = makeModel(
            { { 0, 3 }, { 3, 3 } },
            { first, second });

        ASSERT_TRUE(model);

        const auto result =
            ObjMaterialMapper::map(model.value());

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value().textureCount(), 1u);
    }

    TEST(ObjMaterialMapperTests, DifferentIdsSameFilename)
    {
        auto first = makeBatch(0, 100);
        auto second = makeBatch(1, 200);

        first.material.textureBindings[0].reference.filename =
            "shared.blp";

        second.material.textureBindings[0].reference.filename =
            "shared.blp";

        auto model = makeModel(
            { { 0, 3 }, { 3, 3 } },
            { first, second });

        ASSERT_TRUE(model);

        const auto result =
            ObjMaterialMapper::map(model.value());

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value().textureCount(), 2u);
    }

    TEST(ObjMaterialMapperTests, SupportsFilenameOnlyTexture)
    {
        auto batch = makeBatch(0, 100);

        auto& reference =
            batch.material.textureBindings[0].reference;

        reference.fileDataId.reset();

        reference.filename =
            "world\\textures\\example.blp";

        auto model =
            makeSingleBatchModel(batch);

        ASSERT_TRUE(model);

        const auto result =
            ObjMaterialMapper::map(model.value());

        ASSERT_TRUE(result);

        const auto& texture =
            result.value().textures[0];

        EXPECT_EQ(
            texture.reference.filename,
            reference.filename);

        EXPECT_EQ(
            texture.relativePath,
            "textures/legacy_0.tga");
    }

    TEST(ObjMaterialMapperTests, DeduplicatesFilenameTextures)
    {
        auto first = makeBatch(0, 0);
        auto second = makeBatch(1, 0);

        first.material.textureBindings[0].reference.filename =
            "world\\shared.blp";

        second.material.textureBindings[0].reference.filename =
            "world\\shared.blp";

        auto model = makeModel(
            { { 0, 3 }, { 3, 3 } },
            { first, second });

        ASSERT_TRUE(model);

        const auto result =
            ObjMaterialMapper::map(model.value());

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value().textureCount(), 1u);
    }

    TEST(ObjMaterialMapperTests, DistinctFilenamePaths)
    {
        auto first = makeBatch(0, 0);
        auto second = makeBatch(1, 0);

        first.material.textureBindings[0].reference.filename =
            "world\\first\\shared.blp";

        second.material.textureBindings[0].reference.filename =
            "world\\second\\shared.blp";

        auto model = makeModel(
            { { 0, 3 }, { 3, 3 } },
            { first, second });

        ASSERT_TRUE(model);

        const auto result =
            ObjMaterialMapper::map(model.value());

        ASSERT_TRUE(result);

        const auto& mapping = result.value();

        ASSERT_EQ(mapping.textureCount(), 2u);

        EXPECT_EQ(
            mapping.textures[0].relativePath,
            "textures/legacy_0.tga");

        EXPECT_EQ(
            mapping.textures[1].relativePath,
            "textures/legacy_1.tga");
    }

    TEST(ObjMaterialMapperTests, DoesNotInferMixedIdentity)
    {
        auto first = makeBatch(0, 100);
        auto second = makeBatch(1, 0);

        first.material.textureBindings[0].reference.filename =
            "shared.blp";

        second.material.textureBindings[0].reference.filename =
            "shared.blp";

        auto model = makeModel(
            { { 0, 3 }, { 3, 3 } },
            { first, second });

        ASSERT_TRUE(model);

        const auto result =
            ObjMaterialMapper::map(model.value());

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value().textureCount(), 2u);
    }

    TEST(ObjMaterialMapperTests, MapsInSectionOrder)
    {
        auto model = makeModel(
            { { 0, 3 }, { 3, 3 } },
            {
                makeBatch(1, 200),
                makeBatch(0, 100)
            });

            ASSERT_TRUE(model);

            const auto result =
                ObjMaterialMapper::map(model.value());

            ASSERT_TRUE(result);

            const auto& mapping = result.value();

            EXPECT_EQ(
                mapping.textures[0].reference.fileDataId,
                std::optional<std::uint32_t>{ 100 });

            EXPECT_EQ(
                mapping.textures[1].reference.fileDataId,
                std::optional<std::uint32_t>{ 200 });

            EXPECT_EQ(
                mapping.sectionAssignments[0].sectionIndex,
                0u);

            EXPECT_EQ(
                mapping.sectionAssignments[1].sectionIndex,
                1u);
    }

    TEST(ObjMaterialMapperTests, AcceptsUnsortedSectionRanges)
    {
        auto model = makeModel(
            { { 3, 3 }, { 0, 3 } },
            {
                makeBatch(0, 100),
                makeBatch(1, 200)
            });

            ASSERT_TRUE(model);

            const auto result =
                ObjMaterialMapper::map(model.value());

            ASSERT_TRUE(result);

            EXPECT_EQ(result.value().materialCount(), 2u);
    }

    TEST(ObjMaterialMapperTests, RejectsOverlappingSections)
    {
        auto model = makeModel(
            { { 0, 6 }, { 3, 3 } },
            {
                makeBatch(0, 100),
                makeBatch(1, 200)
            });

            ASSERT_TRUE(model);

            const auto result =
                ObjMaterialMapper::map(model.value());

            ASSERT_FALSE(result);

            EXPECT_EQ(
                result.error().code,
                core::ErrorCode::UnsupportedFormat);
    }

    TEST(ObjMaterialMapperTests, RejectsLeadingGap)
    {
        auto model = makeModel(
            { { 3, 3 } },
            { makeBatch(0, 100) });

        ASSERT_TRUE(model);

        EXPECT_FALSE(
            ObjMaterialMapper::map(model.value()));
    }

    TEST(ObjMaterialMapperTests, RejectsTrailingGap)
    {
        auto model = makeModel(
            { { 0, 3 } },
            { makeBatch(0, 100) });

        ASSERT_TRUE(model);

        EXPECT_FALSE(
            ObjMaterialMapper::map(model.value()));
    }

    TEST(ObjMaterialMapperTests, RejectsEmptySection)
    {
        auto model = makeModel(
            { { 0, 6 }, { 6, 0 } },
            {
                makeBatch(0, 100),
                makeBatch(1, 200)
            });

            ASSERT_TRUE(model);

            EXPECT_FALSE(
                ObjMaterialMapper::map(model.value()));
    }

    TEST(ObjMaterialMapperTests, RejectsMissingRenderBatch)
    {
        auto model = makeModel(
            { { 0, 3 }, { 3, 3 } },
            { makeBatch(0, 100) });

        ASSERT_TRUE(model);

        EXPECT_FALSE(
            ObjMaterialMapper::map(model.value()));
    }

    TEST(ObjMaterialMapperTests, RejectsMultipleRenderBatches)
    {
        auto model = makeModel(
            { { 0, 6 } },
            {
                makeBatch(0, 100),
                makeBatch(0, 200)
            });

            ASSERT_TRUE(model);

            const auto result =
                ObjMaterialMapper::map(model.value());

            ASSERT_FALSE(result);

            EXPECT_EQ(
                result.error().code,
                core::ErrorCode::UnsupportedFormat);
    }

    namespace
    {
        void expectUnsupportedBatch(
            assets::RenderBatchDraft batch)
        {
            auto model =
                makeSingleBatchModel(
                    std::move(batch));

            ASSERT_TRUE(model);

            const auto result =
                ObjMaterialMapper::map(model.value());

            ASSERT_FALSE(result);

            EXPECT_EQ(
                result.error().code,
                core::ErrorCode::UnsupportedFormat);
        }
    }

    TEST(ObjMaterialMapperTests, RejectsAlphaBlend)
    {
        auto batch = makeBatch(0, 100);

        batch.material.state.blendMode =
            assets::BlendMode::AlphaBlend;

        expectUnsupportedBatch(std::move(batch));
    }

    TEST(ObjMaterialMapperTests, RejectsAdditiveBlend)
    {
        auto batch = makeBatch(0, 100);

        batch.material.state.blendMode =
            assets::BlendMode::Additive;

        expectUnsupportedBatch(std::move(batch));
    }

    TEST(ObjMaterialMapperTests, RejectsUnknownBlend)
    {
        auto batch = makeBatch(0, 100);

        batch.material.state.blendMode =
            assets::BlendMode::Unknown;

        expectUnsupportedBatch(std::move(batch));
    }

    TEST(ObjMaterialMapperTests, RejectsDisabledDepthTest)
    {
        auto batch = makeBatch(0, 100);

        batch.material.state.depthTest = false;

        expectUnsupportedBatch(std::move(batch));
    }

    TEST(ObjMaterialMapperTests, RejectsDisabledDepthWrite)
    {
        auto batch = makeBatch(0, 100);

        batch.material.state.depthWrite = false;

        expectUnsupportedBatch(std::move(batch));
    }

    TEST(ObjMaterialMapperTests, RejectsMissingTexture)
    {
        auto batch = makeBatch(0, 100);

        batch.material.textureBindings.clear();

        expectUnsupportedBatch(std::move(batch));
    }

    TEST(ObjMaterialMapperTests, RejectsMultipleTextures)
    {
        auto batch = makeBatch(0, 100);

        auto binding = makeBinding(200);

        binding.slot = 1;

        batch.material.textureBindings.push_back(binding);

        expectUnsupportedBatch(std::move(batch));
    }

    TEST(ObjMaterialMapperTests, RejectsNonzeroTextureSlot)
    {
        auto batch = makeBatch(0, 100);

        batch.material.textureBindings[0].slot = 1;

        expectUnsupportedBatch(std::move(batch));
    }

    TEST(ObjMaterialMapperTests, RejectsUnresolvedTexture)
    {
        auto batch = makeBatch(0, 0);

        expectUnsupportedBatch(std::move(batch));
    }

    TEST(ObjMaterialMapperTests, RejectsUV1)
    {
        auto batch = makeBatch(0, 100);

        batch.material.textureBindings[0].coordinates.source =
            assets::TextureCoordinateSource::UV1;

        expectUnsupportedBatch(std::move(batch));
    }

    TEST(ObjMaterialMapperTests, RejectsEnvironmentCoordinates)
    {
        auto batch = makeBatch(0, 100);

        batch.material.textureBindings[0].coordinates.source =
            assets::TextureCoordinateSource::Environment;

        expectUnsupportedBatch(std::move(batch));
    }

    TEST(ObjMaterialMapperTests, RejectsUnknownCoordinates)
    {
        auto batch = makeBatch(0, 100);

        batch.material.textureBindings[0].coordinates.source =
            assets::TextureCoordinateSource::Unknown;

        expectUnsupportedBatch(std::move(batch));
    }

    TEST(ObjMaterialMapperTests, RejectsUnknownAddressMode)
    {
        auto batch = makeBatch(0, 100);

        batch.material.textureBindings[0].sampler.addressU =
            static_cast<assets::TextureAddressMode>(255);

        expectUnsupportedBatch(std::move(batch));
    }

    TEST(ObjMaterialMapperTests, RejectsMissingDiffuseRgb)
    {
        auto batch = makeBatch(0, 100);

        batch.material.textureBindings[0].diffuseUsage.rgb =
            false;

        expectUnsupportedBatch(std::move(batch));
    }

    TEST(ObjMaterialMapperTests, RejectsDiscardOnlyRgb)
    {
        auto batch = makeBatch(0, 100);

        batch.material.textureBindings[0].diffuseUsage.rgb = false;
        batch.material.textureBindings[0].discardAlphaUsage.rgb = true;

        expectUnsupportedBatch(std::move(batch));
    }

    TEST(ObjMaterialMapperTests, RejectsSpecularUsage)
    {
        auto batch = makeBatch(0, 100);

        batch.material.textureBindings[0].specularUsage.rgb =
            true;

        expectUnsupportedBatch(std::move(batch));
    }

    TEST(ObjMaterialMapperTests, RejectsMaskedWithoutDiscardAlpha)
    {
        auto batch = makeBatch(0, 100, true);

        batch.material.textureBindings[0]
            .discardAlphaUsage.alpha = false;

        expectUnsupportedBatch(std::move(batch));
    }

    TEST(ObjMaterialMapperTests, RejectsMaskedWithoutPreviewAlpha)
    {
        auto batch = makeBatch(0, 100, true);

        batch.material.shader.canDiscard = false;

        expectUnsupportedBatch(std::move(batch));
    }

    TEST(ObjMaterialMapperTests, RejectsOpaquePreviewAlpha)
    {
        auto batch = makeBatch(0, 100);

        batch.material.textureBindings[0].diffuseUsage.alpha = true;

        expectUnsupportedBatch(std::move(batch));
    }

    TEST(ObjMaterialMapperTests, MappingOwnsItsData)
    {
        formats::obj::ObjMaterialMapping mapping;

        {
            auto model = makeSingleBatchModel(
                makeBatch(0, 201609));

            ASSERT_TRUE(model);

            auto result =
                ObjMaterialMapper::map(model.value());

            ASSERT_TRUE(result);

            mapping = std::move(result).value();
        }

        ASSERT_EQ(mapping.materialCount(), 1u);
        ASSERT_EQ(mapping.textureCount(), 1u);

        EXPECT_EQ(
            mapping.materials[0].name,
            "material_0");

        EXPECT_EQ(
            mapping.textures[0].relativePath,
            "textures/201609.tga");
    }

    TEST(ObjMaterialMapperTests, MappingIsDeterministic)
    {
        auto model = makeModel(
            { { 0, 3 }, { 3, 3 } },
            {
                makeBatch(0, 100),
                makeBatch(1, 100, true)
            });

            ASSERT_TRUE(model);

            const auto first =
                ObjMaterialMapper::map(model.value());

            const auto second =
                ObjMaterialMapper::map(model.value());

            ASSERT_TRUE(first);
            ASSERT_TRUE(second);

            EXPECT_EQ(first.value(), second.value());
    }

    TEST(ObjMaterialMapperTests, MapsEmptyModel)
    {
        auto mesh =
            assets::StaticMesh::create({}, {});

        ASSERT_TRUE(mesh);

        auto model =
            assets::ModelAsset::createFromDrafts(
                "Empty",
                std::move(mesh).value(),
                {});

        ASSERT_TRUE(model);

        const auto result =
            ObjMaterialMapper::map(model.value());

        ASSERT_TRUE(result);

        EXPECT_TRUE(result.value().empty());
    }

    TEST(ObjMaterialMapperTests, PreservesDistinctSamplers)
    {
        auto first = makeBatch(0, 100);
        auto second = makeBatch(1, 100);

        first.material.textureBindings[0].sampler.addressU =
            assets::TextureAddressMode::Clamp;

        second.material.textureBindings[0].sampler.addressU =
            assets::TextureAddressMode::Repeat;

        auto model = makeModel(
            { { 0, 3 }, { 3, 3 } },
            { first, second });

        ASSERT_TRUE(model);

        const auto result =
            ObjMaterialMapper::map(model.value());

        ASSERT_TRUE(result);

        const auto& mapping = result.value();

        ASSERT_EQ(mapping.textureCount(), 1u);
        ASSERT_EQ(mapping.materialCount(), 2u);

        EXPECT_EQ(
            mapping.materials[0].sampler.addressU,
            assets::TextureAddressMode::Clamp);

        EXPECT_EQ(
            mapping.materials[1].sampler.addressU,
            assets::TextureAddressMode::Repeat);
    }

    TEST(ObjMaterialMapperTests, DoesNotDeduplicateMaterials)
    {
        auto model = makeModel(
            { { 0, 3 }, { 3, 3 } },
            {
                makeBatch(0, 100),
                makeBatch(1, 100)
            });

            ASSERT_TRUE(model);

            const auto result =
                ObjMaterialMapper::map(model.value());

            ASSERT_TRUE(result);

            const auto& mapping = result.value();

            ASSERT_EQ(mapping.materialCount(), 2u);
            ASSERT_EQ(mapping.textureCount(), 1u);

            EXPECT_EQ(
                mapping.materials[0].name,
                "material_0");

            EXPECT_EQ(
                mapping.materials[1].name,
                "material_1");
    }

    TEST(ObjMaterialMapperTests,
        DeduplicatesRegisteredAliasAndNumericIdentity)
    {
        resource_management::AssetResourceIndex index;

        const resource_management::AssetResourceIndex::
            Registration entry{
                100, "source.blp", "shared.blp"
        };

        ASSERT_TRUE(index.registerBatch(
            std::span(&entry, 1)));

        auto first = makeBatch(0, 100);
        auto second = makeBatch(1, 0);

        second.material.textureBindings[0]
            .reference.filename = "shared.blp";

        auto model = makeModel(
            { { 0, 3 }, { 3, 3 } },
            { first, second });

        ASSERT_TRUE(model);

        auto result =
            ObjMaterialMapper::map(
                model.value(), &index);

        ASSERT_TRUE(result);

        const auto& mapping = result.value();

        ASSERT_EQ(mapping.textureCount(), 1u);
        ASSERT_EQ(mapping.materialCount(), 2u);

        EXPECT_EQ(
            mapping.textures[0].reference.fileDataId,
            100u);

        EXPECT_EQ(
            mapping.textures[0].relativePath,
            "textures/100.tga");

        EXPECT_EQ(
            mapping.materials[0].diffuseTextureIndex,
            mapping.materials[1].diffuseTextureIndex);
    }

    TEST(ObjMaterialMapperTests,
        AliasFirstProducesCanonicalTexturePath)
    {
        resource_management::AssetResourceIndex index;

        const resource_management::AssetResourceIndex::
            Registration entry{
                100, "source.blp", "shared.blp"
        };

        ASSERT_TRUE(index.registerBatch(
            std::span(&entry, 1)));

        auto first = makeBatch(0, 0);
        auto second = makeBatch(1, 100);

        first.material.textureBindings[0]
            .reference.filename = "shared.blp";

        auto model = makeModel(
            { { 0, 3 }, { 3, 3 } },
            { first, second });

        ASSERT_TRUE(model);

        auto result =
            ObjMaterialMapper::map(
                model.value(), &index);

        ASSERT_TRUE(result);

        const auto& mapping = result.value();

        ASSERT_EQ(mapping.textureCount(), 1u);
        ASSERT_EQ(mapping.materialCount(), 2u);

        EXPECT_EQ(
            mapping.textures[0].reference.fileDataId,
            100u);

        EXPECT_EQ(
            mapping.textures[0].relativePath,
            "textures/100.tga");

        EXPECT_EQ(
            mapping.textures[0].reference.filename,
            "shared.blp");
    }

    TEST(ObjMaterialMapperTests,
        IndexDoesNotInferUnregisteredAlias)
    {
        resource_management::AssetResourceIndex index;

        ASSERT_TRUE(
            index.registerFile(100, "source.blp"));

        auto first = makeBatch(0, 100);
        auto second = makeBatch(1, 0);

        first.material.textureBindings[0]
            .reference.filename = "shared.blp";

        second.material.textureBindings[0]
            .reference.filename = "shared.blp";

        auto model = makeModel(
            { { 0, 3 }, { 3, 3 } },
            { first, second });

        ASSERT_TRUE(model);

        auto result =
            ObjMaterialMapper::map(
                model.value(), &index);

        ASSERT_TRUE(result);

        const auto& mapping = result.value();

        ASSERT_EQ(mapping.textureCount(), 2u);

        EXPECT_EQ(
            mapping.textures[0].relativePath,
            "textures/100.tga");

        EXPECT_EQ(
            mapping.textures[1].relativePath,
            "textures/legacy_1.tga");

        EXPECT_FALSE(
            mapping.textures[1]
            .reference.hasFileDataId());
    }

    TEST(ObjMaterialMapperTests,
        ExplicitNumericIdentityTakesPrecedenceOverAlias)
    {
        resource_management::AssetResourceIndex index;

        const resource_management::AssetResourceIndex::
            Registration entry{
                200, "other.blp", "shared.blp"
        };

        ASSERT_TRUE(index.registerBatch(
            std::span(&entry, 1)));

        auto batch = makeBatch(0, 100);

        batch.material.textureBindings[0]
            .reference.filename = "shared.blp";

        auto model = makeSingleBatchModel(batch);

        ASSERT_TRUE(model);

        auto result =
            ObjMaterialMapper::map(
                model.value(), &index);

        ASSERT_TRUE(result);

        ASSERT_EQ(result.value().textureCount(), 1u);

        const auto& texture =
            result.value().textures[0];

        EXPECT_EQ(
            texture.reference.fileDataId,
            100u);

        EXPECT_EQ(
            texture.relativePath,
            "textures/100.tga");
    }

    TEST(ObjMaterialMapperTests,
        CanonicalMappingDoesNotModifyModel)
    {
        resource_management::AssetResourceIndex index;

        const resource_management::AssetResourceIndex::
            Registration entry{
                100, "source.blp", "shared.blp"
        };

        ASSERT_TRUE(index.registerBatch(
            std::span(&entry, 1)));

        auto batch = makeBatch(0, 0);

        batch.material.textureBindings[0]
            .reference.filename = "shared.blp";

        auto model = makeSingleBatchModel(batch);

        ASSERT_TRUE(model);

        const auto original =
            model.value().materials()[0]
            .textureBindings[0].reference;

        auto result =
            ObjMaterialMapper::map(
                model.value(), &index);

        ASSERT_TRUE(result);

        ASSERT_EQ(result.value().textureCount(), 1u);

        EXPECT_EQ(
            result.value().textures[0]
            .reference.fileDataId,
            100u);

        const auto& after =
            model.value().materials()[0]
            .textureBindings[0].reference;

        EXPECT_EQ(after, original);
        EXPECT_FALSE(after.hasFileDataId());
    }

    TEST(ObjMaterialMapperTests,
        CanonicalTextureSharingPreservesDistinctMaterials)
    {
        resource_management::AssetResourceIndex index;

        const resource_management::AssetResourceIndex::
            Registration entry{
                100, "source.blp", "shared.blp"
        };

        ASSERT_TRUE(index.registerBatch(
            std::span(&entry, 1)));

        auto opaque = makeBatch(0, 100, false);
        auto masked = makeBatch(1, 0, true);

        masked.material.textureBindings[0]
            .reference.filename = "shared.blp";

        auto model = makeModel(
            { { 0, 3 }, { 3, 3 } },
            { opaque, masked });

        ASSERT_TRUE(model);

        auto result =
            ObjMaterialMapper::map(
                model.value(), &index);

        ASSERT_TRUE(result);

        const auto& mapping = result.value();

        ASSERT_EQ(mapping.textureCount(), 1u);
        ASSERT_EQ(mapping.materialCount(), 2u);
        ASSERT_EQ(mapping.sectionAssignmentCount(), 2u);

        EXPECT_EQ(
            mapping.materials[0].state.blendMode,
            assets::BlendMode::Opaque);

        EXPECT_EQ(
            mapping.materials[1].state.blendMode,
            assets::BlendMode::Masked);

        EXPECT_FALSE(
            mapping.materials[0].useTextureAlpha);

        EXPECT_TRUE(
            mapping.materials[1].useTextureAlpha);

        EXPECT_EQ(
            mapping.materials[0].diffuseTextureIndex,
            mapping.materials[1].diffuseTextureIndex);

        EXPECT_NE(
            mapping.materials[0].name,
            mapping.materials[1].name);
    }

}