#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <utility>

#include "wow/core/Error.h"
#include "wow/loaders/M2ModelLoader.h"
#include "wow/exporters/ObjModelExporter.h"

#include "../fixtures/M2ModelFixture.h"
#include "../fixtures/FilesystemFixture.h"

namespace wow::exporters
{
    namespace
    {
        using namespace wow::tests::fixtures;

        Bytes makeBlp()
        {
            constexpr std::size_t dataOffset = 1172;

            Bytes data(dataOffset + 4);

            writeMagic(data, 0, "BLP2");

            // Direct content type.

            writeUInt32(data, 4, 1);

            // BGRA8 with 8-bit alpha.

            data[8] = std::byte{ 3 };
            data[9] = std::byte{ 8 };
            data[10] = std::byte{ 8 };

            // 1 x 1 image.

            writeUInt32(data, 12, 1);
            writeUInt32(data, 16, 1);

            // Base mipmap.

            writeUInt32(data, 20, dataOffset);
            writeUInt32(data, 84, 4);

            // BGRA pixel.

            data[1172] = std::byte{ 30 };
            data[1173] = std::byte{ 20 };
            data[1174] = std::byte{ 10 };
            data[1175] = std::byte{ 128 };

            return data;
        }

        std::string readTextFile(
            const std::filesystem::path& path)
        {
            std::ifstream input(
                path,
                std::ios::binary);

            return std::string(
                std::istreambuf_iterator<char>(input),
                std::istreambuf_iterator<char>());
        }
    }

    class ObjModelExporterTests
        : public ::testing::Test
    {
    protected:

        TemporaryDirectory directory;

        std::filesystem::path sourcePath;
        std::filesystem::path outputPath;

        resource_management::AssetResourceIndex index;

        ObjModelExportOptions options;

        void SetUp() override
        {
            ASSERT_FALSE(directory.path().empty());

            sourcePath =
                directory.path() / "sample.blp";

            outputPath =
                directory.path() / "output";

            ASSERT_TRUE(
                writeFile(sourcePath, makeBlp()));

            ASSERT_TRUE(
                index.registerFile(100, sourcePath));

            options.filenameStem = "sample";
        }

        auto loadModel()
        {
            return loaders::M2ModelLoader::load(
                makeChunkedM2(),
                makeSkin());
        }

        auto exportModel(
            const assembly::ResolvedM2Model& model)
        {
            return ObjModelExporter::exportModel(
                model,
                index,
                outputPath,
                options);
        }
    };

    TEST_F(ObjModelExporterTests, ExportsCompletePackage)
    {
        const auto model = loadModel();

        ASSERT_TRUE(model);

        const auto result =
            exportModel(model.value());

        ASSERT_TRUE(result);

        EXPECT_TRUE(
            std::filesystem::is_regular_file(
                outputPath / "sample.obj"));

        EXPECT_TRUE(
            std::filesystem::is_regular_file(
                outputPath / "sample.mtl"));

        EXPECT_TRUE(
            std::filesystem::is_regular_file(
                outputPath / "textures/100.tga"));
    }

    TEST_F(ObjModelExporterTests, ReportsGeometryCounts)
    {
        const auto model = loadModel();

        ASSERT_TRUE(model);

        const auto result =
            exportModel(model.value());

        ASSERT_TRUE(result);

        const auto& report = result.value();

        EXPECT_EQ(report.vertexCount, 3u);
        EXPECT_EQ(report.indexCount, 3u);
        EXPECT_EQ(report.triangleCount, 1u);
        EXPECT_EQ(report.sectionCount, 1u);
        EXPECT_EQ(report.materialCount, 1u);
        EXPECT_EQ(report.textureCount(), 1u);
    }

    TEST_F(ObjModelExporterTests, ReportsOutputPaths)
    {
        const auto model = loadModel();

        ASSERT_TRUE(model);

        const auto result =
            exportModel(model.value());

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value().objPath,
            (outputPath / "sample.obj").make_preferred());

        EXPECT_EQ(
            result.value().mtlPath,
            (outputPath / "sample.mtl").make_preferred());
    }

    TEST_F(ObjModelExporterTests, ReportsTextureMetadata)
    {
        const auto model = loadModel();

        ASSERT_TRUE(model);

        const auto result =
            exportModel(model.value());

        ASSERT_TRUE(result);

        const auto& textures =
            result.value().textureReport.textures;

        ASSERT_EQ(textures.size(), 1u);

        EXPECT_EQ(textures[0].fileDataId, 100u);
        EXPECT_EQ(textures[0].width, 1u);
        EXPECT_EQ(textures[0].height, 1u);
        EXPECT_EQ(textures[0].sourceBytes, 1176u);
        EXPECT_EQ(textures[0].decodedBytes, 4u);
    }

    TEST_F(ObjModelExporterTests, ObjReferencesMaterialLibrary)
    {
        const auto model = loadModel();

        ASSERT_TRUE(model);

        const auto result =
            exportModel(model.value());

        ASSERT_TRUE(result);

        const auto text =
            readTextFile(result.value().objPath);

        EXPECT_NE(
            text.find("mtllib sample.mtl"),
            std::string::npos);

        EXPECT_NE(
            text.find("usemtl material_0"),
            std::string::npos);

        EXPECT_NE(
            text.find("g section_0"),
            std::string::npos);
    }

    TEST_F(ObjModelExporterTests, MtlReferencesDiffuseTexture)
    {
        const auto model = loadModel();

        ASSERT_TRUE(model);

        const auto result =
            exportModel(model.value());

        ASSERT_TRUE(result);

        const auto text =
            readTextFile(result.value().mtlPath);

        EXPECT_NE(
            text.find("newmtl material_0"),
            std::string::npos);

        EXPECT_NE(
            text.find(
                "map_Kd -clamp off textures/100.tga"),
            std::string::npos);
    }

    TEST_F(ObjModelExporterTests, MtlReferencesMaskedAlpha)
    {
        const auto model = loadModel();

        ASSERT_TRUE(model);

        const auto result =
            exportModel(model.value());

        ASSERT_TRUE(result);

        const auto text =
            readTextFile(result.value().mtlPath);

        EXPECT_NE(
            text.find(
                "map_d -imfchan m -clamp off textures/100.tga"),
            std::string::npos);
    }

    TEST_F(ObjModelExporterTests, SupportsOpaqueModel)
    {
        auto m2 = makeChunkedM2();
        auto skin = makeSkin();

        // MD20 payload begins at byte 8.
        // Set native blend mode to opaque.

        writeUInt16(
            m2,
            8 + M2MaterialOffset + 2,
            0);

        // Select Combiners_Opaque.

        writeUInt16(
            skin,
            SkinUnitOffset + 2,
            0);

        const auto model =
            loaders::M2ModelLoader::load(m2, skin);

        ASSERT_TRUE(model);

        const auto result =
            exportModel(model.value());

        ASSERT_TRUE(result);

        const auto text =
            readTextFile(result.value().mtlPath);

        EXPECT_NE(
            text.find("map_Kd"),
            std::string::npos);

        EXPECT_EQ(
            text.find("map_d"),
            std::string::npos);
    }

    TEST_F(ObjModelExporterTests, SupportsCustomFilenameStem)
    {
        options.filenameStem = "custom_model-01";

        const auto model = loadModel();

        ASSERT_TRUE(model);

        const auto result =
            exportModel(model.value());

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value().objPath.filename().string(),
            "custom_model-01.obj");

        EXPECT_EQ(
            result.value().mtlPath.filename().string(),
            "custom_model-01.mtl");

        const auto text =
            readTextFile(result.value().objPath);

        EXPECT_NE(
            text.find("mtllib custom_model-01.mtl"),
            std::string::npos);
    }

    TEST_F(ObjModelExporterTests, SupportsExistingEmptyDirectory)
    {
        ASSERT_TRUE(
            std::filesystem::create_directory(
                outputPath));

        const auto model = loadModel();

        ASSERT_TRUE(model);

        EXPECT_TRUE(exportModel(model.value()));
    }

    TEST_F(ObjModelExporterTests, SupportsNativeCoordinates)
    {
        options.geometryOptions.coordinateSystem =
            ObjCoordinateSystem::Native;

        const auto model = loadModel();

        ASSERT_TRUE(model);

        const auto result =
            exportModel(model.value());

        ASSERT_TRUE(result);

        const auto text =
            readTextFile(result.value().objPath);

        EXPECT_NE(
            text.find("v 0 1 0"),
            std::string::npos);
    }

    TEST_F(ObjModelExporterTests, RejectsEmptyFilenameStem)
    {
        options.filenameStem.clear();

        const auto model = loadModel();

        ASSERT_TRUE(model);

        const auto result =
            exportModel(model.value());

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidArgument);

        EXPECT_FALSE(
            std::filesystem::exists(outputPath));
    }

    TEST_F(ObjModelExporterTests, RejectsFilenameWithExtension)
    {
        options.filenameStem = "sample.obj";

        const auto model = loadModel();

        ASSERT_TRUE(model);

        EXPECT_FALSE(exportModel(model.value()));

        EXPECT_FALSE(
            std::filesystem::exists(outputPath));
    }

    TEST_F(ObjModelExporterTests, RejectsFilenameTraversal)
    {
        options.filenameStem = "../sample";

        const auto model = loadModel();

        ASSERT_TRUE(model);

        EXPECT_FALSE(exportModel(model.value()));

        EXPECT_FALSE(
            std::filesystem::exists(outputPath));
    }

    TEST_F(ObjModelExporterTests, RejectsReservedWindowsFilename)
    {
        options.filenameStem = "cOn";

        const auto model = loadModel();

        ASSERT_TRUE(model);

        EXPECT_FALSE(exportModel(model.value()));

        EXPECT_FALSE(
            std::filesystem::exists(outputPath));
    }

    TEST_F(ObjModelExporterTests, RejectsNonzeroUvChannel)
    {
        options.geometryOptions.uvChannel = 1;

        const auto model = loadModel();

        ASSERT_TRUE(model);

        const auto result =
            exportModel(model.value());

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::UnsupportedFormat);

        EXPECT_FALSE(
            std::filesystem::exists(outputPath));
    }

    TEST_F(ObjModelExporterTests, RejectsUnknownCoordinateSystem)
    {
        options.geometryOptions.coordinateSystem =
            static_cast<ObjCoordinateSystem>(255);

        const auto model = loadModel();

        ASSERT_TRUE(model);

        const auto result =
            exportModel(model.value());

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidArgument);
    }

    TEST_F(ObjModelExporterTests, RejectsEmptyOutputDirectory)
    {
        outputPath.clear();

        const auto model = loadModel();

        ASSERT_TRUE(model);

        const auto result =
            exportModel(model.value());

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidArgument);
    }

    TEST_F(ObjModelExporterTests, RejectsUnresolvedShader)
    {
        auto skin = makeSkin();

        writeUInt16(
            skin,
            SkinUnitOffset + 2,
            0x8024);

        const auto model =
            loaders::M2ModelLoader::load(
                makeChunkedM2(),
                skin);

        ASSERT_TRUE(model);

        EXPECT_FALSE(
            model.value().areAllRenderBatchesResolved());

        const auto result =
            exportModel(model.value());

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::UnsupportedFormat);

        EXPECT_FALSE(
            std::filesystem::exists(outputPath));
    }

    TEST_F(ObjModelExporterTests, RejectsUnsupportedVertexShader)
    {
        auto model = loadModel();

        ASSERT_TRUE(model);

        auto& batch =
            model.value().resolvedRenderBatches[0];

        batch.shaderSelection.vertexShader =
            static_cast<wow::rendering::m2::M2VertexShader>(1);

        const auto result =
            exportModel(model.value());

        ASSERT_FALSE(result);

        EXPECT_NE(
            result.error().message.find(
                "Unsupported native vertex shader"),
            std::string::npos);
    }

    TEST_F(ObjModelExporterTests, RejectsUnsupportedMaskedPixelShader)
    {
        auto model = loadModel();

        ASSERT_TRUE(model);

        auto& batch =
            model.value().resolvedRenderBatches[0];

        batch.shaderSelection.pixelShader =
            wow::rendering::m2::M2PixelShader::Combiners_Opaque;

        const auto result =
            exportModel(model.value());

        ASSERT_FALSE(result);

        EXPECT_NE(
            result.error().message.find(
                "Unsupported masked pixel shader"),
            std::string::npos);
    }

    TEST_F(ObjModelExporterTests, RejectsNonzeroMaterialLayer)
    {
        auto skin = makeSkin();

        writeUInt16(
            skin,
            SkinUnitOffset + 12,
            1);

        const auto model =
            loaders::M2ModelLoader::load(
                makeChunkedM2(),
                skin);

        ASSERT_TRUE(model);

        const auto result =
            exportModel(model.value());

        ASSERT_FALSE(result);

        EXPECT_NE(
            result.error().message.find(
                "material layers"),
            std::string::npos);
    }

    TEST_F(ObjModelExporterTests, RejectsMismatchedBatchCount)
    {
        auto model = loadModel();

        ASSERT_TRUE(model);

        model.value().resolvedRenderBatches.clear();

        const auto result =
            exportModel(model.value());

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidData);
    }

    TEST_F(ObjModelExporterTests, RejectsMismatchedNativeBatchIndex)
    {
        auto model = loadModel();

        ASSERT_TRUE(model);

        model.value()
            .resolvedRenderBatches[0]
            .nativeBatchIndex = 99;

        const auto result =
            exportModel(model.value());

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidData);
    }

    TEST_F(ObjModelExporterTests, RejectsMismatchedGenericBatch)
    {
        auto model = loadModel();

        ASSERT_TRUE(model);

        model.value()
            .resolvedRenderBatches[0]
            .textureResolution.nativeTextureUnit.skinSectionIndex = 99;

        const auto result =
            exportModel(model.value());

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidData);
    }

    TEST_F(ObjModelExporterTests, RejectsMismatchedMaterialState)
    {
        auto model = loadModel();

        ASSERT_TRUE(model);

        auto& state =
            model.value()
            .resolvedRenderBatches[0]
            .resolvedMaterial.state;

        state.twoSided = !state.twoSided;

        const auto result =
            exportModel(model.value());

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidData);
    }

    TEST_F(ObjModelExporterTests, RejectsMismatchedCoordinateLayout)
    {
        auto model = loadModel();

        ASSERT_TRUE(model);

        model.value()
            .resolvedRenderBatches[0]
            .coordinateLayout.vertexShader =
            static_cast<wow::rendering::m2::M2VertexShader>(1);

        const auto result =
            exportModel(model.value());

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidData);
    }

    TEST_F(ObjModelExporterTests, RejectsUnregisteredTexture)
    {
        index.clear();

        const auto model = loadModel();

        ASSERT_TRUE(model);

        const auto result =
            exportModel(model.value());

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::FileNotFound);

        EXPECT_FALSE(
            std::filesystem::exists(outputPath));
    }

    TEST_F(ObjModelExporterTests, RejectsMissingPhysicalTexture)
    {
        ASSERT_TRUE(
            std::filesystem::remove(sourcePath));

        const auto model = loadModel();

        ASSERT_TRUE(model);

        const auto result =
            exportModel(model.value());

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::FileNotFound);

        EXPECT_FALSE(
            std::filesystem::exists(outputPath));
    }

    TEST_F(ObjModelExporterTests, RejectsInvalidBlp)
    {
        auto blp = makeBlp();

        writeMagic(blp, 0, "FAIL");

        ASSERT_TRUE(
            writeFile(sourcePath, blp));

        const auto model = loadModel();

        ASSERT_TRUE(model);

        const auto result =
            exportModel(model.value());

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidMagic);

        EXPECT_FALSE(
            std::filesystem::exists(outputPath));
    }

    TEST_F(ObjModelExporterTests, PreservesNestedTextureErrorContext)
    {
        auto blp = makeBlp();

        writeMagic(blp, 0, "FAIL");

        ASSERT_TRUE(
            writeFile(sourcePath, blp));

        const auto model = loadModel();

        ASSERT_TRUE(model);

        const auto result =
            exportModel(model.value());

        ASSERT_FALSE(result);

        const auto& message =
            result.error().message;

        EXPECT_NE(
            message.find("texture export"),
            std::string::npos);

        EXPECT_NE(
            message.find("FileDataID 100"),
            std::string::npos);

        EXPECT_NE(
            message.find("BLP parsing"),
            std::string::npos);
    }

    TEST_F(ObjModelExporterTests, RejectsFileAsOutputDirectory)
    {
        ASSERT_TRUE(
            writeFile(outputPath, makeBlp()));

        const auto model = loadModel();

        ASSERT_TRUE(model);

        const auto result =
            exportModel(model.value());

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::FileWriteFailed);
    }

    TEST_F(ObjModelExporterTests, RejectsNonemptyOutputDirectory)
    {
        ASSERT_TRUE(
            std::filesystem::create_directory(
                outputPath));

        const auto existing =
            outputPath / "existing.blp";

        ASSERT_TRUE(
            writeFile(existing, makeBlp()));

        const auto model = loadModel();

        ASSERT_TRUE(model);

        const auto result =
            exportModel(model.value());

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidArgument);

        EXPECT_EQ(
            std::filesystem::file_size(existing),
            1176u);

        EXPECT_FALSE(
            std::filesystem::exists(
                outputPath / "sample.obj"));
    }

    TEST_F(ObjModelExporterTests, RejectsOverwritingExistingPackage)
    {
        const auto model = loadModel();

        ASSERT_TRUE(model);

        const auto first =
            exportModel(model.value());

        ASSERT_TRUE(first);

        const auto originalObj =
            readTextFile(first.value().objPath);

        const auto second =
            exportModel(model.value());

        ASSERT_FALSE(second);

        EXPECT_EQ(
            second.error().code,
            core::ErrorCode::InvalidArgument);

        EXPECT_EQ(
            readTextFile(first.value().objPath),
            originalObj);
    }
}