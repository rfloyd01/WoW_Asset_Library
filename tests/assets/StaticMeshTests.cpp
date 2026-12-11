#include <gtest/gtest.h>

#include <cstdint>
#include <limits>
#include <vector>
#include <utility>

#include "wow/core/Error.h"
#include "wow/assets/StaticMesh.h"

namespace wow::assets
{
    namespace
    {
        MeshVertex makeVertex(
            float x,
            float y,
            float z)
        {
            MeshVertex vertex;

            vertex.position = { x, y, z };

            vertex.normal = { 0.0f, 0.0f, 1.0f };

            vertex.textureCoordinates[0] =
            { 0.25f, 0.75f };

            vertex.textureCoordinates[1] =
            { 2.0f, -1.0f };

            return vertex;
        }

        std::vector<MeshVertex> makeTriangle()
        {
            return {
                makeVertex(0.0f, 0.0f, 0.0f),
                makeVertex(1.0f, 0.0f, 0.0f),
                makeVertex(0.0f, 1.0f, 0.0f)
            };
        }
    }

    TEST(StaticMeshTests, CreatesEmptyMesh)
    {
        const auto result =
            StaticMesh::create({}, {});

        ASSERT_TRUE(result);

        EXPECT_TRUE(result.value().empty());
        EXPECT_EQ(result.value().vertexCount(), 0u);
        EXPECT_EQ(result.value().indexCount(), 0u);
        EXPECT_EQ(result.value().triangleCount(), 0u);
    }

    TEST(StaticMeshTests, CreatesSingleTriangle)
    {
        const auto result =
            StaticMesh::create(
                makeTriangle(), { 0, 1, 2 });

        ASSERT_TRUE(result);

        EXPECT_FALSE(result.value().empty());
        EXPECT_EQ(result.value().vertexCount(), 3u);
        EXPECT_EQ(result.value().indexCount(), 3u);
        EXPECT_EQ(result.value().triangleCount(), 1u);
    }

    TEST(StaticMeshTests, CreatesMultipleTriangles)
    {
        const auto result =
            StaticMesh::create(
                makeTriangle(),
                { 0, 1, 2, 2, 1, 0 });

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value().triangleCount(), 2u);
    }

    TEST(StaticMeshTests, PreservesVertexAttributes)
    {
        const auto vertices = makeTriangle();

        const auto result =
            StaticMesh::create(
                vertices, { 0, 1, 2 });

        ASSERT_TRUE(result);

        for (std::size_t i = 0;
            i < vertices.size();
            ++i)
        {
            EXPECT_EQ(
                result.value().vertices()[i],
                vertices[i]);
        }
    }

    TEST(StaticMeshTests, PreservesIndexOrder)
    {
        const auto result =
            StaticMesh::create(
                makeTriangle(), { 2, 0, 1 });

        ASSERT_TRUE(result);

        const auto indices =
            result.value().indices();

        EXPECT_EQ(indices[0], 2u);
        EXPECT_EQ(indices[1], 0u);
        EXPECT_EQ(indices[2], 1u);
    }

    TEST(StaticMeshTests, AcceptsVerticesWithoutTriangles)
    {
        const auto result =
            StaticMesh::create(
                makeTriangle(), {});

        ASSERT_TRUE(result);

        EXPECT_FALSE(result.value().empty());
        EXPECT_EQ(result.value().vertexCount(), 3u);
        EXPECT_EQ(result.value().triangleCount(), 0u);
    }

    TEST(StaticMeshTests, PreservesDegenerateTriangles)
    {
        const auto result =
            StaticMesh::create(
                makeTriangle(), { 0, 0, 0 });

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value().triangleCount(), 1u);
    }

    TEST(StaticMeshTests, Supports32BitIndices)
    {
        std::vector<MeshVertex> vertices(65537);

        const auto result =
            StaticMesh::create(
                vertices, { 0, 65535, 65536 });

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value().indices()[2],
            65536u);
    }

    TEST(StaticMeshTests, CalculatesBoundingBox)
    {
        const auto result =
            StaticMesh::create({
                makeVertex(-2.0f, 3.0f, 1.0f),
                makeVertex(4.0f, -5.0f, 6.0f),
                makeVertex(1.0f, 2.0f, -3.0f)
                }, { 0, 1, 2 });

        ASSERT_TRUE(result);

        const auto& bounds =
            result.value().boundingBox();

        EXPECT_EQ(
            bounds.min,
            (math::Vector3{ -2.0f, -5.0f, -3.0f }));

        EXPECT_EQ(
            bounds.max,
            (math::Vector3{ 4.0f, 3.0f, 6.0f }));
    }

    TEST(StaticMeshTests, CalculatesPositiveOnlyBounds)
    {
        const auto result =
            StaticMesh::create({
                makeVertex(2.0f, 3.0f, 4.0f),
                makeVertex(5.0f, 6.0f, 7.0f)
                }, {});

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value().boundingBox().min,
            (math::Vector3{ 2.0f, 3.0f, 4.0f }));

        EXPECT_EQ(
            result.value().boundingBox().max,
            (math::Vector3{ 5.0f, 6.0f, 7.0f }));
    }

    TEST(StaticMeshTests, CalculatesNegativeOnlyBounds)
    {
        const auto result =
            StaticMesh::create({
                makeVertex(-5.0f, -6.0f, -7.0f),
                makeVertex(-2.0f, -3.0f, -4.0f)
                }, {});

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value().boundingBox().min,
            (math::Vector3{ -5.0f, -6.0f, -7.0f }));

        EXPECT_EQ(
            result.value().boundingBox().max,
            (math::Vector3{ -2.0f, -3.0f, -4.0f }));
    }

    TEST(StaticMeshTests, CalculatesSingleVertexBounds)
    {
        const auto vertex =
            makeVertex(2.0f, -3.0f, 4.0f);

        const auto result =
            StaticMesh::create({ vertex }, {});

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value().boundingBox().min,
            vertex.position);

        EXPECT_EQ(
            result.value().boundingBox().max,
            vertex.position);
    }

    TEST(StaticMeshTests, EmptyMeshHasZeroBounds)
    {
        const auto result =
            StaticMesh::create({}, {});

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value().boundingBox().min,
            math::Vector3{});

        EXPECT_EQ(
            result.value().boundingBox().max,
            math::Vector3{});
    }

    TEST(StaticMeshTests, BoundsIncludeUnreferencedVertices)
    {
        auto vertices = makeTriangle();

        vertices.push_back(
            makeVertex(100.0f, 200.0f, 300.0f));

        const auto result =
            StaticMesh::create(
                vertices, { 0, 1, 2 });

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value().boundingBox().max,
            (math::Vector3{
                100.0f, 200.0f, 300.0f
                }));
    }

    TEST(StaticMeshTests, RejectsIncompleteTriangle)
    {
        const auto result =
            StaticMesh::create(
                makeTriangle(), { 0, 1 });

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidData);
    }

    TEST(StaticMeshTests, RejectsOutOfBoundsIndex)
    {
        const auto result =
            StaticMesh::create(
                makeTriangle(), { 0, 1, 3 });

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidData);
    }

    TEST(StaticMeshTests, RejectsIndicesWithoutVertices)
    {
        const auto result =
            StaticMesh::create({}, { 0, 0, 0 });

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidData);
    }

    TEST(StaticMeshTests, RejectsMaximumInvalidIndex)
    {
        const auto result =
            StaticMesh::create(
                makeTriangle(),
                {
                    0,
                    1,
                    std::numeric_limits<
                        std::uint32_t>::max()
                });

        EXPECT_FALSE(result);
    }

    TEST(StaticMeshTests, RejectsNaNPosition)
    {
        auto vertices = makeTriangle();

        vertices[0].position.x =
            std::numeric_limits<float>::quiet_NaN();

        const auto result =
            StaticMesh::create(
                vertices, { 0, 1, 2 });

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidData);
    }

    TEST(StaticMeshTests, RejectsInfinitePosition)
    {
        auto vertices = makeTriangle();

        vertices[0].position.z =
            std::numeric_limits<float>::infinity();

        const auto result =
            StaticMesh::create(
                vertices, { 0, 1, 2 });

        EXPECT_FALSE(result);
    }

    TEST(StaticMeshTests, OwnsVertexAndIndexData)
    {
        auto vertices = makeTriangle();

        std::vector<std::uint32_t> indices{
            0, 1, 2
        };

        const auto result =
            StaticMesh::create(vertices, indices);

        ASSERT_TRUE(result);

        vertices.clear();
        indices.clear();

        EXPECT_EQ(result.value().vertexCount(), 3u);
        EXPECT_EQ(result.value().indexCount(), 3u);
    }
    TEST(StaticMeshTests, RejectsNonFiniteNormal)
    {
        MeshVertex vertex{};
        vertex.normal.y = std::numeric_limits<float>::infinity();
        EXPECT_FALSE(StaticMesh::create({vertex}, {}));
    }

    TEST(StaticMeshTests, RejectsNonFiniteUV0)
    {
        MeshVertex vertex{};
        vertex.textureCoordinates[0].x = std::numeric_limits<float>::quiet_NaN();
        EXPECT_FALSE(StaticMesh::create({vertex}, {}));
    }

    TEST(StaticMeshTests, RejectsNonFiniteUV1)
    {
        MeshVertex vertex{};
        vertex.textureCoordinates[1].y = std::numeric_limits<float>::infinity();
        EXPECT_FALSE(StaticMesh::create({vertex}, {}));
    }

    TEST(StaticMeshTests, PreservesFiniteUnnormalizedAttributes)
    {
        MeshVertex vertex{};
        vertex.normal = {0, 0, 2};
        vertex.textureCoordinates[1] = {-2, 3};
        auto mesh = StaticMesh::create({vertex}, {0, 0, 0}, {{0, 3}});
        ASSERT_TRUE(mesh);
        EXPECT_EQ(mesh.value().vertices()[0], vertex);
    }

    TEST(StaticMeshTests, AttachesSectionsWithoutCopyingGeometry)
    {
        auto mesh = StaticMesh::create(std::vector<MeshVertex>(3), {0, 1, 2});
        ASSERT_TRUE(mesh);
        const auto* vertices = mesh.value().vertices().data();
        const auto* indices = mesh.value().indices().data();
        auto result = std::move(mesh).value().withSections({{0, 3}, {3, 0}});
        ASSERT_TRUE(result);
        EXPECT_EQ(result.value().vertices().data(), vertices);
        EXPECT_EQ(result.value().indices().data(), indices);
        EXPECT_EQ(result.value().sections().size(), 2u);
    }

    TEST(StaticMeshTests, InvalidSectionAttachmentPreservesOriginal)
    {
        auto mesh = StaticMesh::create(std::vector<MeshVertex>(3), {0, 1, 2}, {{0, 3}});
        ASSERT_TRUE(mesh);
        auto result = std::move(mesh).value().withSections({{3, 3}});
        ASSERT_FALSE(result);
        EXPECT_EQ(result.error().code, core::ErrorCode::OutOfBounds);
        EXPECT_EQ(mesh.value().sections().size(), 1u);
        EXPECT_EQ(mesh.value().indexCount(), 3u);
    }

}