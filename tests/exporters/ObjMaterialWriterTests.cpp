#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <limits>
#include <sstream>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

#include "wow/core/Error.h"
#include "wow/assets/ModelAsset.h"
#include "wow/assets/StaticMesh.h"
#include "wow/assets/MeshVertex.h"
#include "wow/assets/MeshSection.h"
#include "wow/assets/RenderBatchDraft.h"
#include "wow/assets/TextureBinding.h"
#include "wow/assets/TextureCoordinateBinding.h"

#include "wow/formats/obj/ObjWriter.h"
#include "wow/exporters/ObjMaterialMapper.h"

namespace wow::exporters
{
    namespace
    {
        assets::RenderBatchDraft makeBatch(
            std::uint32_t sectionIndex,
            std::uint32_t fileDataId)
        {
            assets::RenderBatchDraft batch;

            batch.sectionIndex = sectionIndex;

            assets::TextureBinding binding;

            binding.slot = 0;

            binding.reference.fileDataId =
                fileDataId;

            binding.coordinates.source =
                assets::TextureCoordinateSource::UV0;

            binding.diffuseUsage.rgb = true;


            batch.material.textureBindings.push_back(
                binding);

            return batch;
        }

        core::Result<assets::ModelAsset> makeModel(
            std::vector<assets::MeshSection> sections =
            { { 0, 3 }, { 3, 3 } })
        {
            std::vector<assets::MeshVertex> vertices(4);

            vertices[0].position = { 0, 0, 0 };
            vertices[1].position = { 2, 0, 0 };
            vertices[2].position = { 2, 3, 0 };
            vertices[3].position = { 0, 3, 0 };

            vertices[0].textureCoordinates[0] =
            { 0, 0 };

            vertices[1].textureCoordinates[0] =
            { 1, 0 };

            vertices[2].textureCoordinates[0] =
            { 1, 1 };

            vertices[3].textureCoordinates[0] =
            { 0, 1 };

            for (auto& vertex : vertices)
            {
                vertex.normal = { 0, 0, 1 };

                vertex.textureCoordinates[1] =
                { 0.25f, 0.75f };
            }

            auto meshResult =
                assets::StaticMesh::create(
                    std::move(vertices),
                    { 0, 1, 2, 0, 2, 3 }, sections);

            if (!meshResult)
            {
                return core::Result<
                    assets::ModelAsset>::failure(
                        meshResult.error());
            }

            std::vector<assets::RenderBatchDraft> batches;

            for (std::size_t i = 0;
                i < sections.size();
                ++i)
            {
                batches.push_back(
                    makeBatch(
                        static_cast<std::uint32_t>(i),
                        static_cast<std::uint32_t>(
                            100 + i)));
            }

            return assets::ModelAsset::createFromDrafts(
                "TestModel",
                std::move(meshResult).value(),
                std::move(batches));
        }

        std::vector<std::string> geometryLines(
            const std::string& text)
        {
            std::istringstream input(text);

            std::vector<std::string> lines;

            std::string line;

            while (std::getline(input, line))
            {
                if (line.starts_with("v ") ||
                    line.starts_with("vt ") ||
                    line.starts_with("vn ") ||
                    line.starts_with("f "))
                {
                    lines.push_back(line);
                }
            }

            return lines;
        }

        std::size_t countLines(
            const std::string& text,
            std::string_view prefix)
        {
            std::istringstream input(text);

            std::string line;

            std::size_t count = 0;

            while (std::getline(input, line))
            {
                if (line.starts_with(prefix))
                {
                    ++count;
                }
            }

            return count;
        }

        template<typename Modifier>
        void expectInvalidMapping(
            Modifier modifier,
            core::ErrorCode expectedCode)
        {
            auto model = makeModel();

            ASSERT_TRUE(model);

            auto mapping =
                ObjMaterialMapper::map(model.value());

            ASSERT_TRUE(mapping);

            modifier(mapping.value());

            std::ostringstream output;

            const auto result =
                formats::obj::ObjWriter::write(
                    output,
                    model.value(),
                    mapping.value(),
                    "test.mtl");

            ASSERT_FALSE(result);

            EXPECT_EQ(
                result.error().code,
                expectedCode);

            EXPECT_TRUE(output.str().empty());
        }
    }

    TEST(ObjMaterialWriterTests, WritesMaterialLibrary)
    {
        auto model = makeModel();

        ASSERT_TRUE(model);

        auto mapping =
            ObjMaterialMapper::map(model.value());

        ASSERT_TRUE(mapping);

        std::ostringstream output;

        ASSERT_TRUE(
            formats::obj::ObjWriter::write(
                output,
                model.value(),
                mapping.value(),
                "test.mtl"));

        EXPECT_NE(
            output.str().find("mtllib test.mtl\n"),
            std::string::npos);

        EXPECT_EQ(
            countLines(output.str(), "mtllib "),
            1u);
    }

    TEST(ObjMaterialWriterTests, WritesSectionGroups)
    {
        auto model = makeModel();

        ASSERT_TRUE(model);

        auto mapping =
            ObjMaterialMapper::map(model.value());

        ASSERT_TRUE(mapping);

        std::ostringstream output;

        ASSERT_TRUE(
            formats::obj::ObjWriter::write(
                output,
                model.value(),
                mapping.value(),
                "test.mtl"));

        const auto text = output.str();

        EXPECT_NE(
            text.find("g section_0\n"),
            std::string::npos);

        EXPECT_NE(
            text.find("g section_1\n"),
            std::string::npos);

        EXPECT_EQ(countLines(text, "g "), 2u);
    }

    TEST(ObjMaterialWriterTests, WritesMaterialAssignments)
    {
        auto model = makeModel();

        ASSERT_TRUE(model);

        auto mapping =
            ObjMaterialMapper::map(model.value());

        ASSERT_TRUE(mapping);

        std::ostringstream output;

        ASSERT_TRUE(
            formats::obj::ObjWriter::write(
                output,
                model.value(),
                mapping.value(),
                "test.mtl"));

        const auto text = output.str();

        EXPECT_NE(
            text.find("usemtl material_0\n"),
            std::string::npos);

        EXPECT_NE(
            text.find("usemtl material_1\n"),
            std::string::npos);

        EXPECT_EQ(countLines(text, "usemtl "), 2u);
    }

    TEST(ObjMaterialWriterTests, AssignsCorrectFaces)
    {
        auto model = makeModel();

        ASSERT_TRUE(model);

        auto mapping =
            ObjMaterialMapper::map(model.value());

        ASSERT_TRUE(mapping);

        std::ostringstream output;

        ASSERT_TRUE(
            formats::obj::ObjWriter::write(
                output,
                model.value(),
                mapping.value(),
                "test.mtl"));

        const auto text = output.str();

        EXPECT_NE(
            text.find(
                "g section_0\n"
                "usemtl material_0\n"
                "f 1/1/1 2/2/2 3/3/3\n"),
            std::string::npos);

        EXPECT_NE(
            text.find(
                "g section_1\n"
                "usemtl material_1\n"
                "f 1/1/1 3/3/3 4/4/4\n"),
            std::string::npos);
    }

    TEST(ObjMaterialWriterTests, WritesSingleSection)
    {
        auto model = makeModel({ { 0, 6 } });

        ASSERT_TRUE(model);

        auto mapping =
            ObjMaterialMapper::map(model.value());

        ASSERT_TRUE(mapping);

        std::ostringstream output;

        ASSERT_TRUE(
            formats::obj::ObjWriter::write(
                output,
                model.value(),
                mapping.value(),
                "test.mtl"));

        const auto text = output.str();

        EXPECT_EQ(countLines(text, "g "), 1u);
        EXPECT_EQ(countLines(text, "usemtl "), 1u);
        EXPECT_EQ(countLines(text, "f "), 2u);

        EXPECT_NE(
            text.find(
                "g section_0\n"
                "usemtl material_0\n"
                "f 1/1/1 2/2/2 3/3/3\n"
                "f 1/1/1 3/3/3 4/4/4\n"),
            std::string::npos);
    }

    TEST(ObjMaterialWriterTests, UsesSuppliedMaterialNames)
    {
        auto model = makeModel();

        ASSERT_TRUE(model);

        auto mapping =
            ObjMaterialMapper::map(model.value());

        ASSERT_TRUE(mapping);

        mapping.value().materials[0].name =
            "trunk_opaque";

        mapping.value().materials[1].name =
            "leaves_masked";

        std::ostringstream output;

        ASSERT_TRUE(
            formats::obj::ObjWriter::write(
                output,
                model.value(),
                mapping.value(),
                "test.mtl"));

        const auto text = output.str();

        EXPECT_NE(
            text.find("usemtl trunk_opaque\n"),
            std::string::npos);

        EXPECT_NE(
            text.find("usemtl leaves_masked\n"),
            std::string::npos);
    }

    TEST(ObjMaterialWriterTests, SupportsSharedMaterial)
    {
        auto model = makeModel();

        ASSERT_TRUE(model);

        auto mapping =
            ObjMaterialMapper::map(model.value());

        ASSERT_TRUE(mapping);

        mapping.value()
            .sectionAssignments[1].materialIndex = 0;

        std::ostringstream output;

        ASSERT_TRUE(
            formats::obj::ObjWriter::write(
                output,
                model.value(),
                mapping.value(),
                "test.mtl"));

        EXPECT_EQ(
            countLines(
                output.str(),
                "usemtl material_0"),
            2u);

        EXPECT_EQ(
            countLines(
                output.str(),
                "usemtl material_1"),
            0u);
    }

    TEST(ObjMaterialWriterTests, GeometryOnlyHasNoMaterials)
    {
        auto model = makeModel();

        ASSERT_TRUE(model);

        std::ostringstream output;

        ASSERT_TRUE(
            formats::obj::ObjWriter::write(
                output,
                model.value().mesh()));

        const auto text = output.str();

        EXPECT_EQ(countLines(text, "mtllib "), 0u);
        EXPECT_EQ(countLines(text, "g "), 0u);
        EXPECT_EQ(countLines(text, "usemtl "), 0u);
    }

    TEST(ObjMaterialWriterTests, PreservesDefaultGeometry)
    {
        auto model = makeModel();

        ASSERT_TRUE(model);

        auto mapping =
            ObjMaterialMapper::map(model.value());

        ASSERT_TRUE(mapping);

        std::ostringstream plain;
        std::ostringstream textured;

        ASSERT_TRUE(
            formats::obj::ObjWriter::write(
                plain,
                model.value().mesh()));

        ASSERT_TRUE(
            formats::obj::ObjWriter::write(
                textured,
                model.value(),
                mapping.value(),
                "test.mtl"));

        EXPECT_EQ(
            geometryLines(plain.str()),
            geometryLines(textured.str()));
    }

    TEST(ObjMaterialWriterTests, PreservesNativeGeometry)
    {
        auto model = makeModel();

        ASSERT_TRUE(model);

        auto mapping =
            ObjMaterialMapper::map(model.value());

        ASSERT_TRUE(mapping);

        formats::obj::ObjWriteOptions options;

        options.coordinateSystem =
            formats::obj::ObjCoordinateSystem::Native;

        std::ostringstream plain;
        std::ostringstream textured;

        ASSERT_TRUE(
            formats::obj::ObjWriter::write(
                plain,
                model.value().mesh(),
                options));

        ASSERT_TRUE(
            formats::obj::ObjWriter::write(
                textured,
                model.value(),
                mapping.value(),
                "test.mtl",
                options));

        EXPECT_EQ(
            geometryLines(plain.str()),
            geometryLines(textured.str()));
    }

    TEST(ObjMaterialWriterTests, PreservesUnflippedUVs)
    {
        auto model = makeModel();

        ASSERT_TRUE(model);

        auto mapping =
            ObjMaterialMapper::map(model.value());

        ASSERT_TRUE(mapping);

        formats::obj::ObjWriteOptions options;

        options.flipV = false;

        std::ostringstream plain;
        std::ostringstream textured;

        ASSERT_TRUE(
            formats::obj::ObjWriter::write(
                plain,
                model.value().mesh(),
                options));

        ASSERT_TRUE(
            formats::obj::ObjWriter::write(
                textured,
                model.value(),
                mapping.value(),
                "test.mtl",
                options));

        EXPECT_EQ(
            geometryLines(plain.str()),
            geometryLines(textured.str()));
    }

    TEST(ObjMaterialWriterTests, DoesNotDuplicateGeometry)
    {
        auto model = makeModel();

        ASSERT_TRUE(model);

        auto mapping =
            ObjMaterialMapper::map(model.value());

        ASSERT_TRUE(mapping);

        std::ostringstream output;

        ASSERT_TRUE(
            formats::obj::ObjWriter::write(
                output,
                model.value(),
                mapping.value(),
                "test.mtl"));

        const auto text = output.str();

        EXPECT_EQ(countLines(text, "v "), 4u);
        EXPECT_EQ(countLines(text, "vt "), 4u);
        EXPECT_EQ(countLines(text, "vn "), 4u);
        EXPECT_EQ(countLines(text, "f "), 2u);
    }

    TEST(ObjMaterialWriterTests, HandlesUnsortedSections)
    {
        auto model = makeModel(
            { { 3, 3 }, { 0, 3 } });

        ASSERT_TRUE(model);

        auto mapping =
            ObjMaterialMapper::map(model.value());

        ASSERT_TRUE(mapping);

        std::ostringstream plain;
        std::ostringstream textured;

        ASSERT_TRUE(
            formats::obj::ObjWriter::write(
                plain,
                model.value().mesh()));

        ASSERT_TRUE(
            formats::obj::ObjWriter::write(
                textured,
                model.value(),
                mapping.value(),
                "test.mtl"));

        EXPECT_EQ(
            geometryLines(plain.str()),
            geometryLines(textured.str()));

        const auto text = textured.str();

        const auto first =
            text.find("g section_1\n");

        const auto second =
            text.find("g section_0\n");

        ASSERT_NE(first, std::string::npos);
        ASSERT_NE(second, std::string::npos);

        EXPECT_LT(first, second);

        EXPECT_NE(
            text.find(
                "g section_1\n"
                "usemtl material_1\n"
                "f 1/1/1 2/2/2 3/3/3\n"),
            std::string::npos);
    }

    TEST(ObjMaterialWriterTests, HandlesUnsortedAssignments)
    {
        auto model = makeModel();

        ASSERT_TRUE(model);

        auto mapping =
            ObjMaterialMapper::map(model.value());

        ASSERT_TRUE(mapping);

        std::ostringstream first;
        std::ostringstream second;

        ASSERT_TRUE(
            formats::obj::ObjWriter::write(
                first,
                model.value(),
                mapping.value(),
                "test.mtl"));

        std::reverse(
            mapping.value().sectionAssignments.begin(),
            mapping.value().sectionAssignments.end());

        ASSERT_TRUE(
            formats::obj::ObjWriter::write(
                second,
                model.value(),
                mapping.value(),
                "test.mtl"));

        EXPECT_EQ(first.str(), second.str());
    }

    TEST(ObjMaterialWriterTests, OutputIsDeterministic)
    {
        auto model = makeModel();

        ASSERT_TRUE(model);

        auto mapping =
            ObjMaterialMapper::map(model.value());

        ASSERT_TRUE(mapping);

        std::ostringstream first;
        std::ostringstream second;

        ASSERT_TRUE(
            formats::obj::ObjWriter::write(
                first,
                model.value(),
                mapping.value(),
                "test.mtl"));

        ASSERT_TRUE(
            formats::obj::ObjWriter::write(
                second,
                model.value(),
                mapping.value(),
                "test.mtl"));

        EXPECT_EQ(first.str(), second.str());
    }

    TEST(ObjMaterialWriterTests, RejectsMissingAssignment)
    {
        expectInvalidMapping(
            [](formats::obj::ObjMaterialMapping& mapping)
            {
                mapping.sectionAssignments.pop_back();
            },
            core::ErrorCode::InvalidData);
    }

    TEST(ObjMaterialWriterTests, RejectsExtraAssignment)
    {
        expectInvalidMapping(
            [](formats::obj::ObjMaterialMapping& mapping)
            {
                mapping.sectionAssignments.push_back(
                    { 0, 0 });
            },
            core::ErrorCode::InvalidData);
    }

    TEST(ObjMaterialWriterTests, RejectsDuplicateAssignment)
    {
        expectInvalidMapping(
            [](formats::obj::ObjMaterialMapping& mapping)
            {
                mapping.sectionAssignments[1]
                    .sectionIndex = 0;
            },
            core::ErrorCode::InvalidData);
    }

    TEST(ObjMaterialWriterTests, RejectsInvalidSectionIndex)
    {
        expectInvalidMapping(
            [](formats::obj::ObjMaterialMapping& mapping)
            {
                mapping.sectionAssignments[0]
                    .sectionIndex = 100;
            },
            core::ErrorCode::OutOfBounds);
    }

    TEST(ObjMaterialWriterTests, RejectsInvalidMaterialIndex)
    {
        expectInvalidMapping(
            [](formats::obj::ObjMaterialMapping& mapping)
            {
                mapping.sectionAssignments[0]
                    .materialIndex = 100;
            },
            core::ErrorCode::OutOfBounds);
    }

    TEST(ObjMaterialWriterTests, RejectsInvalidTextureIndex)
    {
        expectInvalidMapping(
            [](formats::obj::ObjMaterialMapping& mapping)
            {
                mapping.materials[0]
                    .diffuseTextureIndex = 100;
            },
            core::ErrorCode::OutOfBounds);
    }

    TEST(ObjMaterialWriterTests, RejectsEmptyMaterialName)
    {
        expectInvalidMapping(
            [](formats::obj::ObjMaterialMapping& mapping)
            {
                mapping.materials[0].name.clear();
            },
            core::ErrorCode::InvalidData);
    }

    TEST(ObjMaterialWriterTests, RejectsDuplicateMaterialNames)
    {
        expectInvalidMapping(
            [](formats::obj::ObjMaterialMapping& mapping)
            {
                mapping.materials[1].name =
                    mapping.materials[0].name;
            },
            core::ErrorCode::InvalidData);
    }

    TEST(ObjMaterialWriterTests, RejectsMaterialNameWithSpaces)
    {
        expectInvalidMapping(
            [](formats::obj::ObjMaterialMapping& mapping)
            {
                mapping.materials[0].name =
                    "invalid material";
            },
            core::ErrorCode::InvalidData);
    }

    TEST(ObjMaterialWriterTests, RejectsMaterialNameWithNewline)
    {
        expectInvalidMapping(
            [](formats::obj::ObjMaterialMapping& mapping)
            {
                mapping.materials[0].name =
                    "material\nf 1 2 3";
            },
            core::ErrorCode::InvalidData);
    }

    TEST(ObjMaterialWriterTests, RejectsMaterialNameWithComment)
    {
        expectInvalidMapping(
            [](formats::obj::ObjMaterialMapping& mapping)
            {
                mapping.materials[0].name =
                    "material#comment";
            },
            core::ErrorCode::InvalidData);
    }

    TEST(ObjMaterialWriterTests, RejectsUnsupportedCoordinates)
    {
        expectInvalidMapping(
            [](formats::obj::ObjMaterialMapping& mapping)
            {
                mapping.materials[0].coordinates.source =
                    assets::TextureCoordinateSource::UV1;
            },
            core::ErrorCode::UnsupportedFormat);
    }

    namespace
    {
        void expectInvalidExportOptions(
            const std::string& materialLibrary,
            const formats::obj::ObjWriteOptions& options = {})
        {
            auto model = makeModel();

            ASSERT_TRUE(model);

            auto mapping =
                ObjMaterialMapper::map(model.value());

            ASSERT_TRUE(mapping);

            std::ostringstream output;

            const auto result =
                formats::obj::ObjWriter::write(
                    output,
                    model.value(),
                    mapping.value(),
                    materialLibrary,
                    options);

            ASSERT_FALSE(result);

            EXPECT_EQ(
                result.error().code,
                core::ErrorCode::InvalidArgument);

            EXPECT_TRUE(output.str().empty());
        }
    }

    TEST(ObjMaterialWriterTests, RejectsEmptyMaterialLibrary)
    {
        expectInvalidExportOptions("");
    }

    TEST(ObjMaterialWriterTests, RejectsLibraryWithSpaces)
    {
        expectInvalidExportOptions(
            "invalid name.mtl");
    }

    TEST(ObjMaterialWriterTests, RejectsLibraryWithNewline)
    {
        expectInvalidExportOptions(
            "test.mtl\nusemtl invalid");
    }

    TEST(ObjMaterialWriterTests, RejectsLibraryWithComment)
    {
        expectInvalidExportOptions(
            "test.mtl#comment");
    }

    TEST(ObjMaterialWriterTests, RejectsLibrarySubdirectory)
    {
        expectInvalidExportOptions(
            "materials/test.mtl");
    }

    TEST(ObjMaterialWriterTests, RejectsParentDirectory)
    {
        expectInvalidExportOptions("..");
    }

    TEST(ObjMaterialWriterTests, RejectsUV1Option)
    {
        formats::obj::ObjWriteOptions options;

        options.uvChannel = 1;

        expectInvalidExportOptions(
            "test.mtl",
            options);
    }

    TEST(ObjMaterialWriterTests, RejectsInvalidUVChannel)
    {
        formats::obj::ObjWriteOptions options;

        options.uvChannel = 100;

        expectInvalidExportOptions(
            "test.mtl",
            options);
    }

    TEST(ObjMaterialWriterTests, RejectsInvalidCoordinateSystem)
    {
        formats::obj::ObjWriteOptions options;

        options.coordinateSystem =
            static_cast<formats::obj::ObjCoordinateSystem>(255);

        expectInvalidExportOptions(
            "test.mtl",
            options);
    }

    TEST(ObjMaterialWriterTests, RejectsOverlappingSections)
    {
        auto validModel = makeModel();

        ASSERT_TRUE(validModel);

        auto mapping =
            ObjMaterialMapper::map(
                validModel.value());

        ASSERT_TRUE(mapping);

        auto overlappingModel =
            makeModel({ { 0, 6 }, { 3, 3 } });

        ASSERT_TRUE(overlappingModel);

        std::ostringstream output;

        const auto result =
            formats::obj::ObjWriter::write(
                output,
                overlappingModel.value(),
                mapping.value(),
                "test.mtl");

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::UnsupportedFormat);

        EXPECT_TRUE(output.str().empty());
    }

    TEST(ObjMaterialWriterTests, RejectsLeadingGap)
    {
        auto validModel =
            makeModel({ { 0, 6 } });

        ASSERT_TRUE(validModel);

        auto mapping =
            ObjMaterialMapper::map(
                validModel.value());

        ASSERT_TRUE(mapping);

        auto incompleteModel =
            makeModel({ { 3, 3 } });

        ASSERT_TRUE(incompleteModel);

        std::ostringstream output;

        const auto result =
            formats::obj::ObjWriter::write(
                output,
                incompleteModel.value(),
                mapping.value(),
                "test.mtl");

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::UnsupportedFormat);

        EXPECT_TRUE(output.str().empty());
    }

    TEST(ObjMaterialWriterTests, RejectsTrailingGap)
    {
        auto validModel =
            makeModel({ { 0, 6 } });

        ASSERT_TRUE(validModel);

        auto mapping =
            ObjMaterialMapper::map(
                validModel.value());

        ASSERT_TRUE(mapping);

        auto incompleteModel =
            makeModel({ { 0, 3 } });

        ASSERT_TRUE(incompleteModel);

        std::ostringstream output;

        const auto result =
            formats::obj::ObjWriter::write(
                output,
                incompleteModel.value(),
                mapping.value(),
                "test.mtl");

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::UnsupportedFormat);

        EXPECT_TRUE(output.str().empty());
    }

    TEST(ObjMaterialWriterTests, RejectsEmptySection)
    {
        auto validModel = makeModel();

        ASSERT_TRUE(validModel);

        auto mapping =
            ObjMaterialMapper::map(
                validModel.value());

        ASSERT_TRUE(mapping);

        auto emptySectionModel =
            makeModel({ { 0, 6 }, { 6, 0 } });

        ASSERT_TRUE(emptySectionModel);

        std::ostringstream output;

        const auto result =
            formats::obj::ObjWriter::write(
                output,
                emptySectionModel.value(),
                mapping.value(),
                "test.mtl");

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::UnsupportedFormat);

        EXPECT_TRUE(output.str().empty());
    }

    TEST(ObjMaterialWriterTests, WritesEmptyModel)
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

        auto mapping =
            ObjMaterialMapper::map(model.value());

        ASSERT_TRUE(mapping);

        std::ostringstream output;

        ASSERT_TRUE(
            formats::obj::ObjWriter::write(
                output,
                model.value(),
                mapping.value(),
                "empty.mtl"));

        const auto text = output.str();

        EXPECT_EQ(countLines(text, "mtllib "), 1u);
        EXPECT_EQ(countLines(text, "v "), 0u);
        EXPECT_EQ(countLines(text, "vt "), 0u);
        EXPECT_EQ(countLines(text, "vn "), 0u);
        EXPECT_EQ(countLines(text, "f "), 0u);
        EXPECT_EQ(countLines(text, "usemtl "), 0u);
    }

    TEST(ObjMaterialWriterTests, ReportsFailedOutputStream)
    {
        auto model = makeModel();

        ASSERT_TRUE(model);

        auto mapping =
            ObjMaterialMapper::map(model.value());

        ASSERT_TRUE(mapping);

        std::ostringstream output;

        output.setstate(std::ios::badbit);

        const auto result =
            formats::obj::ObjWriter::write(
                output,
                model.value(),
                mapping.value(),
                "test.mtl");

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::FileWriteFailed);
    }

    TEST(ObjMaterialWriterTests, RejectsNonFiniteNormal)
    {
        std::vector<assets::MeshVertex> vertices(3);

        vertices[0].position = { 0, 0, 0 };
        vertices[1].position = { 1, 0, 0 };
        vertices[2].position = { 0, 1, 0 };

        vertices[0].normal.x =
            std::numeric_limits<float>::infinity();

        auto mesh =
            assets::StaticMesh::create(
                std::move(vertices),
                { 0, 1, 2 });

        ASSERT_FALSE(mesh);
        EXPECT_EQ(mesh.error().code, core::ErrorCode::InvalidData);
    }

    namespace
    {
        class TemporaryDirectory
        {
        public:
            TemporaryDirectory()
            {
                const auto root =
                    std::filesystem::temp_directory_path();

                for (std::size_t i = 0; i < 1000; ++i)
                {
                    const auto candidate =
                        root /
                        ("wow_obj_material_tests_" +
                            std::to_string(i));

                    std::error_code error;

                    if (std::filesystem::create_directory(
                        candidate,
                        error))
                    {
                        m_path = candidate;
                        return;
                    }
                }
            }

            ~TemporaryDirectory()
            {
                if (!m_path.empty())
                {
                    std::error_code error;

                    std::filesystem::remove_all(
                        m_path,
                        error);
                }
            }

            TemporaryDirectory(
                const TemporaryDirectory&) = delete;

            TemporaryDirectory& operator=(
                const TemporaryDirectory&) = delete;

            const std::filesystem::path&
                path() const noexcept
            {
                return m_path;
            }

        private:
            std::filesystem::path m_path;
        };

        std::string readTextFile(
            const std::filesystem::path& path)
        {
            std::ifstream input(path);

            return std::string(
                std::istreambuf_iterator<char>(input),
                std::istreambuf_iterator<char>());
        }
    }

    TEST(ObjMaterialWriterTests, WritesMaterialAwareFile)
    {
        TemporaryDirectory directory;

        ASSERT_FALSE(directory.path().empty());

        const auto path =
            directory.path() / "test.obj";

        auto model = makeModel();

        ASSERT_TRUE(model);

        auto mapping =
            ObjMaterialMapper::map(model.value());

        ASSERT_TRUE(mapping);

        ASSERT_TRUE(
            formats::obj::ObjWriter::write(
                path,
                model.value(),
                mapping.value(),
                "test.mtl"));

        ASSERT_TRUE(
            std::filesystem::exists(path));

        const auto text = readTextFile(path);

        EXPECT_NE(
            text.find("mtllib test.mtl\n"),
            std::string::npos);

        EXPECT_EQ(countLines(text, "f "), 2u);
        EXPECT_EQ(countLines(text, "usemtl "), 2u);
    }

    TEST(ObjMaterialWriterTests, FileMatchesStreamOutput)
    {
        TemporaryDirectory directory;

        ASSERT_FALSE(directory.path().empty());

        const auto path =
            directory.path() / "test.obj";

        auto model = makeModel();

        ASSERT_TRUE(model);

        auto mapping =
            ObjMaterialMapper::map(model.value());

        ASSERT_TRUE(mapping);

        std::ostringstream output;

        ASSERT_TRUE(
            formats::obj::ObjWriter::write(
                output,
                model.value(),
                mapping.value(),
                "test.mtl"));

        ASSERT_TRUE(
            formats::obj::ObjWriter::write(
                path,
                model.value(),
                mapping.value(),
                "test.mtl"));

        EXPECT_EQ(
            readTextFile(path),
            output.str());
    }

    TEST(ObjMaterialWriterTests, ReportsMissingOutputDirectory)
    {
        TemporaryDirectory directory;

        ASSERT_FALSE(directory.path().empty());

        const auto path =
            directory.path() /
            "missing" /
            "test.obj";

        auto model = makeModel();

        ASSERT_TRUE(model);

        auto mapping =
            ObjMaterialMapper::map(model.value());

        ASSERT_TRUE(mapping);

        const auto result =
            formats::obj::ObjWriter::write(
                path,
                model.value(),
                mapping.value(),
                "test.mtl");

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::FileOpenFailed);
    }

    TEST(ObjMaterialWriterTests, InvalidMappingDoesNotCreateFile)
    {
        TemporaryDirectory directory;

        ASSERT_FALSE(directory.path().empty());

        const auto path =
            directory.path() / "test.obj";

        auto model = makeModel();

        ASSERT_TRUE(model);

        auto mapping =
            ObjMaterialMapper::map(model.value());

        ASSERT_TRUE(mapping);

        mapping.value().sectionAssignments.clear();

        const auto result =
            formats::obj::ObjWriter::write(
                path,
                model.value(),
                mapping.value(),
                "test.mtl");

        ASSERT_FALSE(result);

        EXPECT_FALSE(
            std::filesystem::exists(path));
    }

    TEST(ObjMaterialWriterTests, InvalidMappingPreservesExistingFile)
    {
        TemporaryDirectory directory;

        ASSERT_FALSE(directory.path().empty());

        const auto path =
            directory.path() / "test.obj";

        {
            std::ofstream output(path);

            ASSERT_TRUE(output);

            output << "Existing OBJ content";
        }

        auto model = makeModel();

        ASSERT_TRUE(model);

        auto mapping =
            ObjMaterialMapper::map(model.value());

        ASSERT_TRUE(mapping);

        mapping.value().materials[0].name.clear();

        const auto result =
            formats::obj::ObjWriter::write(
                path,
                model.value(),
                mapping.value(),
                "test.mtl");

        ASSERT_FALSE(result);

        EXPECT_EQ(
            readTextFile(path),
            "Existing OBJ content");
    }

    TEST(ObjMaterialWriterTests, ValidationMatchesWriteRejection)
    {
        const auto model = makeModel();
        ASSERT_TRUE(model);
        auto mapping = ObjMaterialMapper::map(model.value());
        ASSERT_TRUE(mapping);
        ASSERT_TRUE(formats::obj::ObjWriter::validate(model.value(), mapping.value(), "sample.mtl"));
        mapping.value().sectionAssignments.clear();
        const auto validation = formats::obj::ObjWriter::validate(model.value(), mapping.value(), "sample.mtl");
        std::ostringstream output;
        const auto written = formats::obj::ObjWriter::write(output, model.value(), mapping.value(), "sample.mtl");
        ASSERT_FALSE(validation);
        ASSERT_FALSE(written);
        EXPECT_EQ(validation.error().code, written.error().code);
        EXPECT_EQ(validation.error().message, written.error().message);
        EXPECT_TRUE(output.str().empty());
    }

    TEST(ObjMaterialWriterTests, RejectsUnsafeMaterialLibraryFilenames)
    {
        const auto model = makeModel();
        ASSERT_TRUE(model);
        const auto mapping = ObjMaterialMapper::map(model.value());
        ASSERT_TRUE(mapping);
        for (const auto* name : {"-sample.mtl", "CON.mtl", "lPt9.mtl", "sample.mtl."})
        {
            SCOPED_TRACE(name);
            std::ostringstream output;
            const auto result = formats::obj::ObjWriter::write(output, model.value(), mapping.value(), name);
            ASSERT_FALSE(result);
            EXPECT_EQ(result.error().code, core::ErrorCode::InvalidArgument);
            EXPECT_TRUE(output.str().empty());
        }
    }
}
