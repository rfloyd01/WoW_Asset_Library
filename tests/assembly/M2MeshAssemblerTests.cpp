#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <limits>
#include <vector>

#include "wow/core/Error.h"
#include "wow/assembly/M2MeshAssembler.h"
#include "wow/formats/m2/skin/SkinTopology.h"

namespace wow::assembly
{
    namespace
    {
        using formats::m2::M2Vertex;

        using formats::m2::skin::SkinHeader;
        using formats::m2::skin::SkinTopology;
        using formats::m2::skin::SkinTopologyParser;
        using formats::m2::skin::SkinHeaderSize;
        using formats::m2::skin::SkinHeaderMagic;

        void appendUint16(
            std::vector<std::byte>& data,
            std::uint16_t value)
        {
            data.push_back(
                static_cast<std::byte>(
                    value & 0xFFu));

            data.push_back(
                static_cast<std::byte>(
                    (value >> 8) & 0xFFu));
        }

        core::Result<SkinTopology> makeTopology(
            std::initializer_list<std::uint16_t> lookup,
            std::initializer_list<std::uint16_t> indices)
        {
            std::vector<std::byte> data(
                SkinHeaderSize);

            SkinHeader header;

            header.magic = SkinHeaderMagic;

            header.vertexLookup = {
                static_cast<std::uint32_t>(
                    lookup.size()),
                static_cast<std::uint32_t>(
                    data.size())
            };

            for (const auto value : lookup)
            {
                appendUint16(data, value);
            }

            header.triangleIndices = {
                static_cast<std::uint32_t>(
                    indices.size()),
                static_cast<std::uint32_t>(
                    data.size())
            };

            for (const auto value : indices)
            {
                appendUint16(data, value);
            }

            return SkinTopologyParser::parse(
                data, header);
        }

        std::vector<M2Vertex> makeVertices()
        {
            std::vector<M2Vertex> vertices(3);

            vertices[0].position =
            { 0.0f, 0.0f, 0.0f };

            vertices[1].position =
            { 1.0f, 0.0f, 0.0f };

            vertices[2].position =
            { 0.0f, 1.0f, 0.0f };

            for (auto& vertex : vertices)
            {
                vertex.normal =
                { 0.0f, 0.0f, 1.0f };

                vertex.boneWeights =
                { 255, 0, 0, 0 };

                vertex.boneIndices =
                { 0, 0, 0, 0 };

                vertex.textureCoordinates[0] =
                { 0.25f, 0.75f };

                vertex.textureCoordinates[1] =
                { 2.0f, -1.0f };
            }

            return vertices;
        }
    }

    TEST(M2MeshAssemblerTests, AssemblesEmptyMesh)
    {
        const auto topology =
            makeTopology({}, {});

        ASSERT_TRUE(topology);

        const auto result =
            M2MeshAssembler::assemble(
                {}, topology.value());

        ASSERT_TRUE(result);

        EXPECT_TRUE(result.value().empty());
    }

    TEST(M2MeshAssemblerTests, AssemblesSingleTriangle)
    {
        const auto topology =
            makeTopology({ 0, 1, 2 }, { 0, 1, 2 });

        ASSERT_TRUE(topology);

        const auto vertices = makeVertices();

        const auto result =
            M2MeshAssembler::assemble(
                vertices, topology.value());

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value().vertexCount(), 3u);
        EXPECT_EQ(result.value().indexCount(), 3u);
        EXPECT_EQ(result.value().triangleCount(), 1u);
    }

    TEST(M2MeshAssemblerTests, PreservesVertexPositions)
    {
        const auto topology =
            makeTopology({ 0, 1, 2 }, { 0, 1, 2 });

        ASSERT_TRUE(topology);

        const auto vertices = makeVertices();

        const auto result =
            M2MeshAssembler::assemble(
                vertices, topology.value());

        ASSERT_TRUE(result);

        for (std::size_t i = 0;
            i < vertices.size();
            ++i)
        {
            EXPECT_EQ(
                result.value().vertices()[i].position,
                vertices[i].position);
        }
    }

    TEST(M2MeshAssemblerTests, PreservesVertexNormals)
    {
        const auto topology =
            makeTopology({ 0, 1, 2 }, { 0, 1, 2 });

        ASSERT_TRUE(topology);

        auto vertices = makeVertices();

        vertices[1].normal =
        { 0.5f, -0.25f, 0.75f };

        const auto result =
            M2MeshAssembler::assemble(
                vertices, topology.value());

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value().vertices()[1].normal,
            vertices[1].normal);
    }

    TEST(M2MeshAssemblerTests, PreservesBothUVChannels)
    {
        const auto topology =
            makeTopology({ 0, 1, 2 }, { 0, 1, 2 });

        ASSERT_TRUE(topology);

        const auto vertices = makeVertices();

        const auto result =
            M2MeshAssembler::assemble(
                vertices, topology.value());

        ASSERT_TRUE(result);

        for (std::size_t i = 0;
            i < vertices.size();
            ++i)
        {
            EXPECT_EQ(
                result.value()
                .vertices()[i].textureCoordinates,
                vertices[i].textureCoordinates);
        }
    }

    TEST(M2MeshAssemblerTests, ResolvesNonIdentityLookup)
    {
        const auto topology =
            makeTopology({ 2, 0, 1 }, { 0, 1, 2 });

        ASSERT_TRUE(topology);

        const auto vertices = makeVertices();

        const auto result =
            M2MeshAssembler::assemble(
                vertices, topology.value());

        ASSERT_TRUE(result);

        const auto indices =
            result.value().indices();

        EXPECT_EQ(indices[0], 2u);
        EXPECT_EQ(indices[1], 0u);
        EXPECT_EQ(indices[2], 1u);
    }

    TEST(M2MeshAssemblerTests, PreservesUnreferencedVertices)
    {
        const auto topology =
            makeTopology({ 0, 2 }, { 0, 1, 0 });

        ASSERT_TRUE(topology);

        const auto vertices = makeVertices();

        const auto result =
            M2MeshAssembler::assemble(
                vertices, topology.value());

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value().vertexCount(), 3u);

        EXPECT_EQ(
            result.value().vertices()[1].position,
            vertices[1].position);
    }

    TEST(M2MeshAssemblerTests, CalculatesMeshBounds)
    {
        const auto topology =
            makeTopology({ 0, 1, 2 }, { 0, 1, 2 });

        ASSERT_TRUE(topology);

        const auto vertices = makeVertices();

        const auto result =
            M2MeshAssembler::assemble(
                vertices, topology.value());

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value().boundingBox().min,
            (math::Vector3{ 0.0f, 0.0f, 0.0f }));

        EXPECT_EQ(
            result.value().boundingBox().max,
            (math::Vector3{ 1.0f, 1.0f, 0.0f }));
    }

    TEST(M2MeshAssemblerTests, OwnsAssembledGeometry)
    {
        const auto result = []()
            {
                const auto topology =
                    makeTopology({ 0, 1, 2 }, { 0, 1, 2 });

                const auto vertices = makeVertices();

                return M2MeshAssembler::assemble(
                    vertices, topology.value());
            }();

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value().vertexCount(), 3u);
        EXPECT_EQ(result.value().triangleCount(), 1u);
    }

    TEST(M2MeshAssemblerTests, RejectsInvalidM2Reference)
    {
        const auto topology =
            makeTopology({ 0, 1, 3 }, { 0, 1, 2 });

        ASSERT_TRUE(topology);

        const auto vertices = makeVertices();

        const auto result =
            M2MeshAssembler::assemble(
                vertices, topology.value());

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidData);
    }

    TEST(M2MeshAssemblerTests, RejectsUnusedInvalidReference)
    {
        const auto topology =
            makeTopology(
                { 0, 1, 2, 999 },
                { 0, 1, 2 });

        ASSERT_TRUE(topology);

        const auto vertices = makeVertices();

        const auto result =
            M2MeshAssembler::assemble(
                vertices, topology.value());

        EXPECT_FALSE(result);
    }

    TEST(M2MeshAssemblerTests, RejectsMissingM2Vertices)
    {
        const auto topology =
            makeTopology({ 0 }, { 0, 0, 0 });

        ASSERT_TRUE(topology);

        const auto result =
            M2MeshAssembler::assemble(
                {}, topology.value());

        EXPECT_FALSE(result);
    }

    TEST(M2MeshAssemblerTests, PropagatesInvalidMeshPosition)
    {
        const auto topology =
            makeTopology({ 0, 1, 2 }, { 0, 1, 2 });

        ASSERT_TRUE(topology);

        auto vertices = makeVertices();

        vertices[0].position.y =
            std::numeric_limits<float>::quiet_NaN();

        const auto result =
            M2MeshAssembler::assemble(
                vertices, topology.value());

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidData);
    }
    TEST(M2MeshAssemblerTests, AssemblesSectionedGeometryWithRemappedIndices)
    {
        const auto topology = makeTopology({2, 0, 1}, {0, 1, 2});
        ASSERT_TRUE(topology);
        const auto vertices = makeVertices();
        formats::m2::skin::SkinSubmesh section{};
        section.triangleCount = 3;
        const auto result = M2MeshAssembler::assembleSectioned(vertices, topology.value(),
            std::span{&section, 1});
        ASSERT_TRUE(result);
        ASSERT_EQ(result.value().sections().size(), 1u);
        EXPECT_EQ(result.value().sections()[0].indexCount, 3u);
        EXPECT_EQ((std::vector<std::uint32_t>{result.value().indices().begin(),
            result.value().indices().end()}), (std::vector<std::uint32_t>{2, 0, 1}));
    }

    TEST(M2MeshAssemblerTests, SectionedGeometryRejectsUnsupportedLevel)
    {
        const auto topology = makeTopology({0, 1, 2}, {0, 1, 2});
        ASSERT_TRUE(topology);
        const auto vertices = makeVertices();
        formats::m2::skin::SkinSubmesh section{};
        section.level = 1;
        section.triangleCount = 3;
        const auto result = M2MeshAssembler::assembleSectioned(vertices, topology.value(),
            std::span{&section, 1});
        ASSERT_FALSE(result);
        EXPECT_EQ(result.error().code, core::ErrorCode::UnsupportedFormat);
    }
}
