#include <gtest/gtest.h>

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "wow/assets/ModelAsset.h"
#include "wow/assets/MeshVertex.h"
#include "wow/assets/StaticMesh.h"
#include "wow/assets/MeshSection.h"
#include "wow/assets/RenderBatch.h"
#include "wow/core/Error.h"

namespace wow::assets
{
    namespace
    {
        StaticMesh makeMesh()
        {
            std::vector<MeshVertex> vertices(4);

            vertices[0].position = { 0, 0, 0 };
            vertices[1].position = { 1, 0, 0 };
            vertices[2].position = { 1, 1, 0 };
            vertices[3].position = { 0, 1, 0 };

            auto result = StaticMesh::create(
                std::move(vertices),
                { 0, 1, 2, 0, 2, 3 });

            return std::move(result).value();
        }

        RenderBatch makeBatch(
            std::uint32_t sectionIndex = 0)
        {
            RenderBatch batch;

            batch.sectionIndex = sectionIndex;

            return batch;
        }

        core::Result<ModelAsset> makeModel()
        {
            return ModelAsset::create(
                "TestModel",
                makeMesh(),
                { { 0, 3 }, { 3, 3 } },
                { makeBatch(0), makeBatch(1) });
        }
    }

    TEST(ModelAssetTests, CreatesValidModel)
    {
        const auto result = makeModel();

        ASSERT_TRUE(result);

        EXPECT_FALSE(result.value().empty());
    }

    TEST(ModelAssetTests, PreservesName)
    {
        const auto result = makeModel();

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value().name(), "TestModel");
    }

    TEST(ModelAssetTests, PreservesGeometryCounts)
    {
        const auto result = makeModel();

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value().vertexCount(), 4u);
        EXPECT_EQ(result.value().indexCount(), 6u);
        EXPECT_EQ(result.value().triangleCount(), 2u);
    }

    TEST(ModelAssetTests, PreservesMeshSections)
    {
        const auto result = makeModel();

        ASSERT_TRUE(result);

        const auto sections =
            result.value().sections();

        ASSERT_EQ(sections.size(), 2u);

        EXPECT_EQ(sections[0].firstIndex, 0u);
        EXPECT_EQ(sections[0].indexCount, 3u);

        EXPECT_EQ(sections[1].firstIndex, 3u);
        EXPECT_EQ(sections[1].indexCount, 3u);
    }

    TEST(ModelAssetTests, PreservesRenderBatches)
    {
        const auto result = makeModel();

        ASSERT_TRUE(result);

        const auto batches =
            result.value().renderBatches();

        ASSERT_EQ(batches.size(), 2u);

        EXPECT_EQ(batches[0].sectionIndex, 0u);
        EXPECT_EQ(batches[1].sectionIndex, 1u);
    }

    TEST(ModelAssetTests, ReportsCollectionCounts)
    {
        const auto result = makeModel();

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value().sectionCount(), 2u);
        EXPECT_EQ(result.value().renderBatchCount(), 2u);
    }

    TEST(ModelAssetTests, PreservesBoundingBox)
    {
        const auto result = makeModel();

        ASSERT_TRUE(result);

        const math::Vector3 expectedMin{ 0, 0, 0 };
        const math::Vector3 expectedMax{ 1, 1, 0 };

        EXPECT_EQ(
            result.value().boundingBox().min,
            expectedMin);

        EXPECT_EQ(
            result.value().boundingBox().max,
            expectedMax);
    }

    TEST(ModelAssetTests, CountsAllTextureBindings)
    {
        auto first = makeBatch(0);
        auto second = makeBatch(1);

        first.textureBindings.resize(2);
        second.textureBindings.resize(3);

        const auto result = ModelAsset::create(
            "TestModel",
            makeMesh(),
            { { 0, 3 }, { 3, 3 } },
            { first, second });

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value().textureBindingCount(),
            5u);
    }

    TEST(ModelAssetTests, RejectsMisalignedSectionStart)
    {
        const auto result = ModelAsset::create(
            "TestModel",
            makeMesh(),
            { { 1, 3 } },
            {});

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidData);
    }

    TEST(ModelAssetTests, RejectsMisalignedSectionCount)
    {
        const auto result = ModelAsset::create(
            "TestModel",
            makeMesh(),
            { { 0, 4 } },
            {});

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidData);
    }

    TEST(ModelAssetTests, RejectsSectionOutsideIndexBuffer)
    {
        const auto result = ModelAsset::create(
            "TestModel",
            makeMesh(),
            { { 6, 3 } },
            {});

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::OutOfBounds);
    }

    TEST(ModelAssetTests, RejectsInvalidRenderBatchSection)
    {
        const auto result = ModelAsset::create(
            "TestModel",
            makeMesh(),
            { { 0, 3 } },
            { makeBatch(1) });

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::OutOfBounds);
    }

    TEST(ModelAssetTests, RejectsBatchWithoutSections)
    {
        const auto result = ModelAsset::create(
            "TestModel",
            makeMesh(),
            {},
            { makeBatch() });

        EXPECT_FALSE(result);
    }

    TEST(ModelAssetTests, RejectsInvalidLaterSection)
    {
        const auto result = ModelAsset::create(
            "TestModel",
            makeMesh(),
            { { 0, 3 }, { 6, 3 } },
            {});

        ASSERT_FALSE(result);

        EXPECT_NE(
            result.error().message.find("section 1"),
            std::string::npos);
    }

    TEST(ModelAssetTests, RejectsInvalidLaterBatch)
    {
        const auto result = ModelAsset::create(
            "TestModel",
            makeMesh(),
            { { 0, 3 } },
            { makeBatch(0), makeBatch(1) });

        ASSERT_FALSE(result);

        EXPECT_NE(
            result.error().message.find("batch 1"),
            std::string::npos);
    }

    TEST(ModelAssetTests, AllowsEmptyName)
    {
        const auto result = ModelAsset::create(
            "",
            makeMesh(),
            {},
            {});

        ASSERT_TRUE(result);

        EXPECT_TRUE(result.value().name().empty());
    }

    TEST(ModelAssetTests, AllowsEmptyModel)
    {
        auto meshResult =
            StaticMesh::create({}, {});

        ASSERT_TRUE(meshResult);

        const auto result = ModelAsset::create(
            "EmptyModel",
            std::move(meshResult).value(),
            {},
            {});

        ASSERT_TRUE(result);

        EXPECT_TRUE(result.value().empty());
        EXPECT_EQ(result.value().vertexCount(), 0u);
        EXPECT_EQ(result.value().renderBatchCount(), 0u);
    }

    TEST(ModelAssetTests, AllowsGeometryWithoutSections)
    {
        const auto result = ModelAsset::create(
            "TestModel",
            makeMesh(),
            {},
            {});

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value().triangleCount(), 2u);
        EXPECT_EQ(result.value().sectionCount(), 0u);
    }

    TEST(ModelAssetTests, AllowsSectionsWithoutBatches)
    {
        const auto result = ModelAsset::create(
            "TestModel",
            makeMesh(),
            { { 0, 6 } },
            {});

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value().sectionCount(), 1u);
        EXPECT_EQ(result.value().renderBatchCount(), 0u);
    }

    TEST(ModelAssetTests, AllowsMultipleBatchesPerSection)
    {
        auto first = makeBatch(0);
        auto second = makeBatch(0);

        second.material.blendMode =
            BlendMode::Additive;

        const auto result = ModelAsset::create(
            "TestModel",
            makeMesh(),
            { { 0, 6 } },
            { first, second });

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value().sectionCount(), 1u);
        EXPECT_EQ(result.value().renderBatchCount(), 2u);

        // Geometry is not duplicated.
        EXPECT_EQ(result.value().triangleCount(), 2u);
    }

    TEST(ModelAssetTests, AllowsOverlappingSections)
    {
        const auto result = ModelAsset::create(
            "TestModel",
            makeMesh(),
            { { 0, 6 }, { 3, 3 } },
            {});

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value().sectionCount(), 2u);
    }

    TEST(ModelAssetTests, AllowsEmptySectionAtBufferEnd)
    {
        const auto result = ModelAsset::create(
            "TestModel",
            makeMesh(),
            { { 6, 0 } },
            {});

        ASSERT_TRUE(result);

        EXPECT_TRUE(result.value().sections()[0].empty());
    }

    TEST(ModelAssetTests, AllowsUnknownMaterialState)
    {
        auto batch = makeBatch();

        batch.material.blendMode =
            BlendMode::Unknown;

        const auto result = ModelAsset::create(
            "TestModel",
            makeMesh(),
            { { 0, 6 } },
            { batch });

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value().renderBatches()[0]
            .material.blendMode,
            BlendMode::Unknown);
    }

    TEST(ModelAssetTests, OwnsInputCollections)
    {
        std::string name = "Original";

        std::vector<MeshSection> sections
        {
            { 0, 6 }
        };

        std::vector<RenderBatch> batches
        {
            makeBatch()
        };

        const auto result = ModelAsset::create(
            name,
            makeMesh(),
            sections,
            batches);

        ASSERT_TRUE(result);

        name = "Changed";
        sections.clear();
        batches.clear();

        EXPECT_EQ(result.value().name(), "Original");
        EXPECT_EQ(result.value().sectionCount(), 1u);
        EXPECT_EQ(result.value().renderBatchCount(), 1u);
    }
}