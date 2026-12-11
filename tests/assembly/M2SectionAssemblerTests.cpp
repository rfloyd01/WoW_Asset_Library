#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>
#include <string>
#include <utility>

#include "wow/assembly/M2SectionAssembler.h"
#include "wow/assets/MeshVertex.h"
#include "wow/core/Error.h"

namespace wow::assembly
{
    namespace
    {
        core::Result<assets::StaticMesh> createMesh(
            std::size_t triangleCount)
        {
            std::vector<assets::MeshVertex> vertices(3);

            vertices[0].position = { 0.0f, 0.0f, 0.0f };
            vertices[1].position = { 1.0f, 0.0f, 0.0f };
            vertices[2].position = { 0.0f, 1.0f, 0.0f };

            std::vector<std::uint32_t> indices;

            indices.reserve(triangleCount * 3);

            for (std::size_t i = 0;
                i < triangleCount;
                ++i)
            {
                indices.push_back(0);
                indices.push_back(1);
                indices.push_back(2);
            }

            return assets::StaticMesh::create(
                std::move(vertices),
                std::move(indices));
        }

        formats::m2::skin::SkinSubmesh createSubmesh(
            std::uint16_t firstIndex,
            std::uint16_t indexCount,
            std::uint16_t submeshId = 0)
        {
            formats::m2::skin::SkinSubmesh submesh;

            submesh.submeshId = submeshId;
            submesh.triangleStart = firstIndex;
            submesh.triangleCount = indexCount;

            return submesh;
        }
    }

    TEST(M2SectionAssemblerTests, AcceptsEmptySubmeshArray)
    {
        const auto mesh = createMesh(4);
        ASSERT_TRUE(mesh);

        const auto result = M2SectionAssembler::assemble(
            mesh.value(),
            {});

        ASSERT_TRUE(result);
        EXPECT_TRUE(result.value().empty());
    }

    TEST(M2SectionAssemblerTests, AssemblesSingleSection)
    {
        const auto mesh = createMesh(4);
        ASSERT_TRUE(mesh);

        const std::array submeshes
        {
            createSubmesh(0, 12)
        };

        const auto result = M2SectionAssembler::assemble(
            mesh.value(),
            submeshes);

        ASSERT_TRUE(result);
        ASSERT_EQ(result.value().size(), 1u);

        EXPECT_EQ(result.value()[0].firstIndex, 0u);
        EXPECT_EQ(result.value()[0].indexCount, 12u);
    }

    TEST(M2SectionAssemblerTests, AssemblesMultipleSections)
    {
        const auto mesh = createMesh(4);
        ASSERT_TRUE(mesh);

        const std::array submeshes
        {
            createSubmesh(0, 3),
            createSubmesh(3, 6),
            createSubmesh(9, 3)
        };

        const auto result = M2SectionAssembler::assemble(
            mesh.value(),
            submeshes);

        ASSERT_TRUE(result);
        ASSERT_EQ(result.value().size(), 3u);

        EXPECT_EQ(result.value()[0],
            (assets::MeshSection{ 0, 3 }));

        EXPECT_EQ(result.value()[1],
            (assets::MeshSection{ 3, 6 }));

        EXPECT_EQ(result.value()[2],
            (assets::MeshSection{ 9, 3 }));
    }

    TEST(M2SectionAssemblerTests, PreservesSectionOrder)
    {
        const auto mesh = createMesh(4);
        ASSERT_TRUE(mesh);

        const std::array submeshes
        {
            createSubmesh(9, 3),
            createSubmesh(0, 3),
            createSubmesh(3, 6)
        };

        const auto result = M2SectionAssembler::assemble(
            mesh.value(),
            submeshes);

        ASSERT_TRUE(result);
        ASSERT_EQ(result.value().size(), 3u);

        EXPECT_EQ(result.value()[0].firstIndex, 9u);
        EXPECT_EQ(result.value()[1].firstIndex, 0u);
        EXPECT_EQ(result.value()[2].firstIndex, 3u);
    }

    TEST(M2SectionAssemblerTests, AcceptsDuplicateSubmeshIds)
    {
        const auto mesh = createMesh(4);
        ASSERT_TRUE(mesh);

        const std::array submeshes
        {
            createSubmesh(0, 6, 7),
            createSubmesh(6, 6, 7)
        };

        const auto result = M2SectionAssembler::assemble(
            mesh.value(),
            submeshes);

        ASSERT_TRUE(result);
        ASSERT_EQ(result.value().size(), 2u);

        EXPECT_EQ(result.value()[0].firstIndex, 0u);
        EXPECT_EQ(result.value()[1].firstIndex, 6u);
    }

    TEST(M2SectionAssemblerTests, AcceptsOverlappingSections)
    {
        const auto mesh = createMesh(4);
        ASSERT_TRUE(mesh);

        const std::array submeshes
        {
            createSubmesh(0, 9),
            createSubmesh(6, 6)
        };

        const auto result = M2SectionAssembler::assemble(
            mesh.value(),
            submeshes);

        ASSERT_TRUE(result);
        EXPECT_EQ(result.value().size(), 2u);
    }

    TEST(M2SectionAssemblerTests, AcceptsGapsBetweenSections)
    {
        const auto mesh = createMesh(4);
        ASSERT_TRUE(mesh);

        const std::array submeshes
        {
            createSubmesh(0, 3),
            createSubmesh(9, 3)
        };

        const auto result = M2SectionAssembler::assemble(
            mesh.value(),
            submeshes);

        ASSERT_TRUE(result);
        EXPECT_EQ(result.value().size(), 2u);
    }

    TEST(M2SectionAssemblerTests, AcceptsIdenticalSections)
    {
        const auto mesh = createMesh(4);
        ASSERT_TRUE(mesh);

        const std::array submeshes
        {
            createSubmesh(0, 12),
            createSubmesh(0, 12)
        };

        const auto result = M2SectionAssembler::assemble(
            mesh.value(),
            submeshes);

        ASSERT_TRUE(result);
        ASSERT_EQ(result.value().size(), 2u);

        EXPECT_EQ(result.value()[0], result.value()[1]);
    }

    TEST(M2SectionAssemblerTests, AcceptsEmptySection)
    {
        const auto mesh = createMesh(4);
        ASSERT_TRUE(mesh);

        const std::array submeshes
        {
            createSubmesh(3, 0)
        };

        const auto result = M2SectionAssembler::assemble(
            mesh.value(),
            submeshes);

        ASSERT_TRUE(result);
        ASSERT_EQ(result.value().size(), 1u);

        EXPECT_TRUE(result.value()[0].empty());
    }

    TEST(M2SectionAssemblerTests, AcceptsEmptySectionAtEnd)
    {
        const auto mesh = createMesh(4);
        ASSERT_TRUE(mesh);

        const std::array submeshes
        {
            createSubmesh(12, 0)
        };

        const auto result = M2SectionAssembler::assemble(
            mesh.value(),
            submeshes);

        ASSERT_TRUE(result);
        EXPECT_EQ(result.value()[0].firstIndex, 12u);
    }

    TEST(M2SectionAssemblerTests, AcceptsEmptyMesh)
    {
        const auto mesh =
            assets::StaticMesh::create({}, {});

        ASSERT_TRUE(mesh);

        const auto result = M2SectionAssembler::assemble(
            mesh.value(),
            {});

        ASSERT_TRUE(result);
        EXPECT_TRUE(result.value().empty());
    }

    TEST(M2SectionAssemblerTests, RejectsMisalignedStart)
    {
        const auto mesh = createMesh(4);
        ASSERT_TRUE(mesh);

        const std::array submeshes
        {
            createSubmesh(1, 6)
        };

        const auto result = M2SectionAssembler::assemble(
            mesh.value(),
            submeshes);

        ASSERT_FALSE(result);

        EXPECT_EQ(result.error().code,
            core::ErrorCode::InvalidData);
    }

    TEST(M2SectionAssemblerTests, RejectsMisalignedCount)
    {
        const auto mesh = createMesh(4);
        ASSERT_TRUE(mesh);

        const std::array submeshes
        {
            createSubmesh(3, 7)
        };

        const auto result = M2SectionAssembler::assemble(
            mesh.value(),
            submeshes);

        ASSERT_FALSE(result);

        EXPECT_EQ(result.error().code,
            core::ErrorCode::InvalidData);
    }

    TEST(M2SectionAssemblerTests, RejectsStartBeyondBuffer)
    {
        const auto mesh = createMesh(4);
        ASSERT_TRUE(mesh);

        const std::array submeshes
        {
            createSubmesh(15, 0)
        };

        const auto result = M2SectionAssembler::assemble(
            mesh.value(),
            submeshes);

        ASSERT_FALSE(result);

        EXPECT_EQ(result.error().code,
            core::ErrorCode::OutOfBounds);
    }

    TEST(M2SectionAssemblerTests, RejectsRangeBeyondBuffer)
    {
        const auto mesh = createMesh(4);
        ASSERT_TRUE(mesh);

        const std::array submeshes
        {
            createSubmesh(9, 6)
        };

        const auto result = M2SectionAssembler::assemble(
            mesh.value(),
            submeshes);

        ASSERT_FALSE(result);

        EXPECT_EQ(result.error().code,
            core::ErrorCode::OutOfBounds);
    }

    TEST(M2SectionAssemblerTests, RejectsNonemptySectionAtEnd)
    {
        const auto mesh = createMesh(4);
        ASSERT_TRUE(mesh);

        const std::array submeshes
        {
            createSubmesh(12, 3)
        };

        const auto result = M2SectionAssembler::assemble(
            mesh.value(),
            submeshes);

        ASSERT_FALSE(result);

        EXPECT_EQ(result.error().code,
            core::ErrorCode::OutOfBounds);
    }

    TEST(M2SectionAssemblerTests, RejectsSectionInEmptyMesh)
    {
        const auto mesh =
            assets::StaticMesh::create({}, {});

        ASSERT_TRUE(mesh);

        const std::array submeshes
        {
            createSubmesh(0, 3)
        };

        const auto result = M2SectionAssembler::assemble(
            mesh.value(),
            submeshes);

        ASSERT_FALSE(result);

        EXPECT_EQ(result.error().code,
            core::ErrorCode::OutOfBounds);
    }

    TEST(M2SectionAssemblerTests, RejectsUnsupportedLevel)
    {
        const auto mesh = createMesh(4);
        ASSERT_TRUE(mesh);

        auto submesh = createSubmesh(0, 12);
        submesh.level = 1;

        const std::array submeshes{ submesh };

        const auto result = M2SectionAssembler::assemble(
            mesh.value(),
            submeshes);

        ASSERT_FALSE(result);

        EXPECT_EQ(result.error().code,
            core::ErrorCode::UnsupportedFormat);
    }

    TEST(M2SectionAssemblerTests, RejectsInvalidLaterSection)
    {
        const auto mesh = createMesh(4);
        ASSERT_TRUE(mesh);

        const std::array submeshes
        {
            createSubmesh(0, 6),
            createSubmesh(6, 9)
        };

        const auto result = M2SectionAssembler::assemble(
            mesh.value(),
            submeshes);

        ASSERT_FALSE(result);

        EXPECT_EQ(result.error().code,
            core::ErrorCode::OutOfBounds);
    }

    TEST(M2SectionAssemblerTests, ReportsFailingSectionIndex)
    {
        const auto mesh = createMesh(4);
        ASSERT_TRUE(mesh);

        const std::array submeshes
        {
            createSubmesh(0, 3),
            createSubmesh(3, 3),
            createSubmesh(6, 9)
        };

        const auto result = M2SectionAssembler::assemble(
            mesh.value(),
            submeshes);

        ASSERT_FALSE(result);

        EXPECT_NE(
            result.error().message.find("section 2"),
            std::string::npos);
    }

    TEST(M2SectionAssemblerTests, PreservesInputMesh)
    {
        const auto mesh = createMesh(4);
        ASSERT_TRUE(mesh);

        const auto originalBounds =
            mesh.value().boundingBox();

        const std::array submeshes
        {
            createSubmesh(0, 6),
            createSubmesh(6, 6)
        };

        const auto result = M2SectionAssembler::assemble(
            mesh.value(),
            submeshes);

        ASSERT_TRUE(result);

        EXPECT_EQ(mesh.value().vertexCount(), 3u);
        EXPECT_EQ(mesh.value().indexCount(), 12u);
        EXPECT_EQ(mesh.value().boundingBox(), originalBounds);
    }

    TEST(M2SectionAssemblerTests, AssemblesDesolaceRockRanges)
    {
        const auto mesh = createMesh(316);
        ASSERT_TRUE(mesh);

        const std::array submeshes
        {
            createSubmesh(0, 948)
        };

        const auto result = M2SectionAssembler::assemble(
            mesh.value(),
            submeshes);

        ASSERT_TRUE(result);
        ASSERT_EQ(result.value().size(), 1u);

        EXPECT_EQ(result.value()[0].firstIndex, 0u);
        EXPECT_EQ(result.value()[0].indexCount, 948u);
        EXPECT_EQ(result.value()[0].triangleCount(), 316u);
    }

    TEST(M2SectionAssemblerTests, AssemblesCanopyTreeRanges)
    {
        const auto mesh = createMesh(175);
        ASSERT_TRUE(mesh);

        const std::array submeshes
        {
            createSubmesh(0,   270, 0),
            createSubmesh(270, 198, 0),
            createSubmesh(468, 12,  0),
            createSubmesh(480, 45,  0)
        };

        const auto result = M2SectionAssembler::assemble(
            mesh.value(),
            submeshes);

        ASSERT_TRUE(result);

        const auto& sections = result.value();

        ASSERT_EQ(sections.size(), 4u);

        EXPECT_EQ(sections[0],
            (assets::MeshSection{ 0, 270 }));

        EXPECT_EQ(sections[1],
            (assets::MeshSection{ 270, 198 }));

        EXPECT_EQ(sections[2],
            (assets::MeshSection{ 468, 12 }));

        EXPECT_EQ(sections[3],
            (assets::MeshSection{ 480, 45 }));

        EXPECT_EQ(sections[0].triangleCount(), 90u);
        EXPECT_EQ(sections[1].triangleCount(), 66u);
        EXPECT_EQ(sections[2].triangleCount(), 4u);
        EXPECT_EQ(sections[3].triangleCount(), 15u);

        std::size_t totalTriangles = 0;

        for (const auto& section : sections)
        {
            totalTriangles += section.triangleCount();
        }

        EXPECT_EQ(totalTriangles, 175u);
    }
}
