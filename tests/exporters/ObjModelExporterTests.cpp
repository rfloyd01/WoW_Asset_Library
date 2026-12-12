#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <memory>
#include <span>
#include <vector>
#include <string>
#include <utility>

#include "wow/core/Error.h"
#include "wow/loaders/M2ModelLoader.h"
#include "wow/exporters/ObjModelExporter.h"
#include "wow/exporters/m2/M2ObjExportCompatibility.h"
#include "wow/loaders/AssetLoadingContext.h"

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

        class CountingModelTextureProvider final
            : public resource_management::ResourceProvider
        {
        public:
            explicit CountingModelTextureProvider(
                std::shared_ptr<const resource_management::AssetResourceIndex> index)
                : m_provider(std::move(index)) {}

            [[nodiscard]] core::Result<resource_management::BinaryResource> read(
                const assets::ResourceIdentity& identity) const override
            {
                ++m_reads;
                return m_provider.read(identity);
            }

            [[nodiscard]] std::size_t readCount() const noexcept { return m_reads; }

        private:
            resource_management::FilesystemResourceProvider m_provider;
            mutable std::size_t m_reads = 0;
        };

        // Creates a two-section common asset using the same accepted native
        // material semantics, but with different texture resources.
        core::Result<assets::ModelAsset> makeTwoTextureModel(const assets::ModelAsset& original)
        {
            auto mesh = assets::StaticMesh::create(
                {original.mesh().vertices().begin(), original.mesh().vertices().end()},
                {0, 1, 2, 0, 1, 2}, {{0, 3}, {3, 3}});
            if (!mesh)
                return core::Result<assets::ModelAsset>::failure(std::move(mesh).error());
            auto first = original.materials()[0];
            auto second = first;
            second.textureBindings[0].reference.fileDataId = 200;
            auto batch = original.renderBatches()[0];
            auto secondBatch = batch;
            secondBatch.sectionIndex = 1;
            secondBatch.materialIndex = 1;
            return assets::ModelAsset::create(original.name(), std::move(mesh).value(),
                {batch, secondBatch}, {std::move(first), std::move(second)});
        }

        bool hasStagingDirectory(const std::filesystem::path& parent)
        {
            for (const auto& entry : std::filesystem::directory_iterator(parent))
                if (entry.path().filename().string().starts_with(".wow-export-")) return true;
            return false;
        }

        // Simulate a destination created by an independent writer between
        // initial validation and publication. Its contents must survive.
        class DestinationConflictProvider final : public resource_management::ResourceProvider
        {
        public:
            DestinationConflictProvider(std::shared_ptr<const resource_management::AssetResourceIndex> index,
                std::filesystem::path destination)
                : m_provider(std::move(index)), m_destination(std::move(destination)) {}

            [[nodiscard]] core::Result<resource_management::BinaryResource> read(
                const assets::ResourceIdentity& identity) const override
            {
                std::filesystem::create_directories(m_destination);
                std::ofstream sentinel(m_destination / "keep.txt");
                sentinel << "keep";
                sentinel.close();
                if (!sentinel)
                    return core::Result<resource_management::BinaryResource>::failure({
                        core::ErrorCode::FileWriteFailed, "Could not create test sentinel", std::nullopt});
                return m_provider.read(identity);
            }
        private:
            resource_management::FilesystemResourceProvider m_provider;
            std::filesystem::path m_destination;
        };

        // Obstruct only the final OBJ writer, after the texture read has begun.
        class ObjWriteConflictProvider final : public resource_management::ResourceProvider
        {
        public:
            ObjWriteConflictProvider(std::shared_ptr<const resource_management::AssetResourceIndex> index,
                std::filesystem::path parent)
                : m_provider(std::move(index)), m_parent(std::move(parent)) {}

            [[nodiscard]] core::Result<resource_management::BinaryResource> read(
                const assets::ResourceIdentity& identity) const override
            {
                for (const auto& entry : std::filesystem::directory_iterator(m_parent))
                {
                    if (entry.path().filename().string().starts_with(".wow-export-"))
                    {
                        std::filesystem::create_directory(entry.path() / "sample.obj");
                        return m_provider.read(identity);
                    }
                }
                return core::Result<resource_management::BinaryResource>::failure({
                    core::ErrorCode::FileWriteFailed, "Test staging directory not found", std::nullopt});
            }
        private:
            resource_management::FilesystemResourceProvider m_provider;
            std::filesystem::path m_parent;
        };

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
            auto compatibility = m2::M2ObjExportCompatibility::validate(model);
            if (!compatibility)
                return core::Result<ObjModelExportReport>::failure(std::move(compatibility).error());
            loaders::AssetLoadingContext context(std::make_shared<resource_management::AssetResourceIndex>(index));
            return ObjModelExporter::exportModel(
                model.model,
                context,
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
            formats::obj::ObjCoordinateSystem::Native;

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
            static_cast<formats::obj::ObjCoordinateSystem>(255);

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
    TEST_F(ObjModelExporterTests, ExportsCommonOnlyModel)
    {
        const auto model = loaders::M2ModelLoader::loadAsset(makeChunkedM2(), makeSkin());
        ASSERT_TRUE(model);
        loaders::AssetLoadingContext context(std::make_shared<resource_management::AssetResourceIndex>(index));
        const auto result = ObjModelExporter::exportModel(model.value(), context, outputPath, options);
        ASSERT_TRUE(result);
        EXPECT_EQ(result.value().textureCount(), 1u);
        EXPECT_TRUE(std::filesystem::is_regular_file(outputPath / "sample.obj"));
    }

    TEST_F(ObjModelExporterTests, CommonOnlyRejectsNonzeroMaterialLayer)
    {
        auto skin = makeSkin();
        writeUInt16(skin, SkinUnitOffset + 12, 1);
        const auto model = loaders::M2ModelLoader::loadAsset(makeChunkedM2(), skin);
        ASSERT_TRUE(model);
        loaders::AssetLoadingContext context(std::make_shared<resource_management::AssetResourceIndex>(index));
        const auto result = ObjModelExporter::exportModel(model.value(), context, outputPath, options);
        ASSERT_FALSE(result);
        EXPECT_EQ(result.error().code, core::ErrorCode::UnsupportedFormat);
        EXPECT_NE(result.error().message.find("material layers"), std::string::npos);
        EXPECT_FALSE(std::filesystem::exists(outputPath));
    }

    TEST_F(ObjModelExporterTests, CommonOnlyRejectsUnresolvedShader)
    {
        auto skin = makeSkin();
        writeUInt16(skin, SkinUnitOffset + 2, 0x8024);
        const auto model = loaders::M2ModelLoader::loadAsset(makeChunkedM2(), skin);
        ASSERT_TRUE(model);
        loaders::AssetLoadingContext context(std::make_shared<resource_management::AssetResourceIndex>(index));
        const auto result = ObjModelExporter::exportModel(model.value(), context, outputPath, options);
        ASSERT_FALSE(result);
        EXPECT_EQ(result.error().code, core::ErrorCode::UnsupportedFormat);
        EXPECT_FALSE(std::filesystem::exists(outputPath));
    }

    TEST_F(ObjModelExporterTests, CommonOnlyRejectsUnsupportedRecognizedShader)
    {
        auto skin = makeSkin();
        // Recognized edge-fade vertex shader with one modulated texture.
        writeUInt16(skin, SkinUnitOffset + 2, 0x8022);
        const auto model = loaders::M2ModelLoader::loadAsset(makeChunkedM2(), skin);
        ASSERT_TRUE(model);
        ASSERT_EQ(model.value().materials()[0].shader.knowledge,
            assets::ShaderKnowledge::RecognizedPartial);
        ASSERT_TRUE(model.value().renderBatches()[0].renderingMetadataResolved);
        EXPECT_EQ(model.value().materials()[0].shader.simpleTextureShading,
            assets::SimpleTextureShading::Unknown);
        loaders::AssetLoadingContext context(std::make_shared<resource_management::AssetResourceIndex>(index));
        const auto result = ObjModelExporter::exportModel(model.value(), context, outputPath, options);
        ASSERT_FALSE(result);
        EXPECT_EQ(result.error().code, core::ErrorCode::UnsupportedFormat);
        EXPECT_FALSE(std::filesystem::exists(outputPath));
    }

    TEST_F(ObjModelExporterTests, CommonOnlyRejectsUnresolvedNativeMaterialFlags)
    {
        auto bytes = makeChunkedM2();
        writeUInt16(bytes, 8 + M2MaterialOffset, 0x8000);
        const auto model = loaders::M2ModelLoader::loadAsset(bytes, makeSkin());
        ASSERT_TRUE(model);
        EXPECT_FALSE(model.value().renderBatches()[0].renderingMetadataResolved);
        loaders::AssetLoadingContext context(std::make_shared<resource_management::AssetResourceIndex>(index));
        const auto result = ObjModelExporter::exportModel(model.value(), context, outputPath, options);
        ASSERT_FALSE(result);
        EXPECT_EQ(result.error().code, core::ErrorCode::UnsupportedFormat);
        EXPECT_FALSE(std::filesystem::exists(outputPath));
    }

    TEST_F(ObjModelExporterTests, DistinctCommonModelsReuseContextTexture)
    {
        const auto masked = loaders::M2ModelLoader::loadAsset(makeChunkedM2(), makeSkin());
        ASSERT_TRUE(masked);
        auto opaqueBytes = makeChunkedM2();
        auto opaqueSkin = makeSkin();
        writeUInt16(opaqueBytes, 8 + M2MaterialOffset + 2, 0);
        writeUInt16(opaqueSkin, SkinUnitOffset + 2, 0);
        const auto opaque = loaders::M2ModelLoader::loadAsset(opaqueBytes, opaqueSkin);
        ASSERT_TRUE(opaque);
        ASSERT_NE(masked.value().materials()[0].state.blendMode,
            opaque.value().materials()[0].state.blendMode);
        auto sharedIndex = std::make_shared<resource_management::AssetResourceIndex>(index);
        auto provider = std::make_shared<CountingModelTextureProvider>(sharedIndex);
        loaders::AssetLoadingContext context(sharedIndex, provider);
        const auto first = ObjModelExporter::exportModel(masked.value(), context, outputPath, options);
        ASSERT_TRUE(first);
        EXPECT_EQ(provider->readCount(), 1u);
        ASSERT_EQ(context.textures().size(), 1u);
        const auto secondPath = directory.path() / "second";
        const auto second = ObjModelExporter::exportModel(opaque.value(), context, secondPath, options);
        ASSERT_TRUE(second);
        EXPECT_EQ(provider->readCount(), 1u);
        EXPECT_EQ(context.textures().size(), 1u);
        EXPECT_EQ(readTextFile(outputPath / "textures/100.tga"),
                  readTextFile(secondPath / "textures/100.tga"));
        EXPECT_NE(readTextFile(first.value().mtlPath).find("map_d"), std::string::npos);
        EXPECT_EQ(readTextFile(second.value().mtlPath).find("map_d"), std::string::npos);
    }

    TEST_F(ObjModelExporterTests, CommonModelResolvesRegisteredFilenameAlias)
    {
        const auto original = loaders::M2ModelLoader::loadAsset(makeChunkedM2(), makeSkin());
        ASSERT_TRUE(original);
        const auto& model = original.value();
        std::vector<assets::Material> materials(model.materials().begin(), model.materials().end());
        auto& reference = materials[0].textureBindings[0].reference;
        reference.fileDataId.reset();
        reference.filename = "alias.blp";
        std::vector<assets::RenderBatch> batches(model.renderBatches().begin(), model.renderBatches().end());
        const auto aliasModel = assets::ModelAsset::create(model.name(), model.mesh(),
            std::move(batches), std::move(materials));
        ASSERT_TRUE(aliasModel);
        auto sharedIndex = std::make_shared<resource_management::AssetResourceIndex>();
        const resource_management::AssetResourceIndex::Registration entry{100, sourcePath, "alias.blp"};
        ASSERT_TRUE(sharedIndex->registerBatch(std::span(&entry, 1)));
        loaders::AssetLoadingContext context(sharedIndex);
        const auto result = ObjModelExporter::exportModel(aliasModel.value(), context, outputPath, options);
        ASSERT_TRUE(result);
        EXPECT_TRUE(std::filesystem::is_regular_file(outputPath / "textures/100.tga"));
        EXPECT_FALSE(aliasModel.value().materials()[0].textureBindings[0].reference.hasFileDataId());
    }

    TEST_F(ObjModelExporterTests, LateTextureFailureLeavesNoNewPackage)
    {
        const auto original = loaders::M2ModelLoader::loadAsset(makeChunkedM2(), makeSkin());
        ASSERT_TRUE(original);
        const auto model = makeTwoTextureModel(original.value());
        ASSERT_TRUE(model);
        auto bad = makeBlp();
        writeMagic(bad, 0, "FAIL");
        const auto badPath = directory.path() / "bad.blp";
        ASSERT_TRUE(writeFile(badPath, bad));
        ASSERT_TRUE(index.registerFile(200, badPath));
        auto sharedIndex = std::make_shared<resource_management::AssetResourceIndex>(index);
        auto provider = std::make_shared<CountingModelTextureProvider>(sharedIndex);
        loaders::AssetLoadingContext context(sharedIndex, provider);

        auto result = ObjModelExporter::exportModel(model.value(), context, outputPath, options);
        ASSERT_FALSE(result);
        EXPECT_EQ(result.error().code, core::ErrorCode::InvalidMagic);
        EXPECT_NE(result.error().message.find("FileDataID 200"), std::string::npos);
        EXPECT_EQ(provider->readCount(), 2u);
        EXPECT_EQ(context.textures().size(), 1u);
        EXPECT_FALSE(std::filesystem::exists(outputPath));
        EXPECT_FALSE(hasStagingDirectory(directory.path()));

        // Fix the failed source; failed entries must not poison the cache.
        ASSERT_TRUE(writeFile(badPath, makeBlp()));
        context.clearCaches();
        result = ObjModelExporter::exportModel(model.value(), context, outputPath, options);
        ASSERT_TRUE(result);
        EXPECT_EQ(result.value().textureCount(), 2u);
        EXPECT_TRUE(std::filesystem::is_regular_file(outputPath / "textures/100.tga"));
        EXPECT_TRUE(std::filesystem::is_regular_file(outputPath / "textures/200.tga"));
        EXPECT_FALSE(hasStagingDirectory(directory.path()));
    }

    TEST_F(ObjModelExporterTests, LateTextureFailurePreservesExistingEmptyDestination)
    {
        const auto original = loaders::M2ModelLoader::loadAsset(makeChunkedM2(), makeSkin());
        ASSERT_TRUE(original);
        const auto model = makeTwoTextureModel(original.value());
        ASSERT_TRUE(model);
        auto bad = makeBlp();
        writeMagic(bad, 0, "FAIL");
        const auto badPath = directory.path() / "bad.blp";
        ASSERT_TRUE(writeFile(badPath, bad));
        ASSERT_TRUE(index.registerFile(200, badPath));
        ASSERT_TRUE(std::filesystem::create_directory(outputPath));
        loaders::AssetLoadingContext context(std::make_shared<resource_management::AssetResourceIndex>(index));
        const auto result = ObjModelExporter::exportModel(model.value(), context, outputPath, options);
        ASSERT_FALSE(result);
        EXPECT_EQ(result.error().code, core::ErrorCode::InvalidMagic);
        EXPECT_EQ(context.textures().size(), 1u);
        ASSERT_TRUE(std::filesystem::is_directory(outputPath));
        EXPECT_TRUE(std::filesystem::is_empty(outputPath));
        EXPECT_FALSE(hasStagingDirectory(directory.path()));
    }

    TEST_F(ObjModelExporterTests, PublicationConflictPreservesDestinationContents)
    {
        const auto model = loaders::M2ModelLoader::loadAsset(makeChunkedM2(), makeSkin());
        ASSERT_TRUE(model);
        auto sharedIndex = std::make_shared<resource_management::AssetResourceIndex>(index);
        auto provider = std::make_shared<DestinationConflictProvider>(sharedIndex, outputPath);
        loaders::AssetLoadingContext context(sharedIndex, provider);
        const auto result = ObjModelExporter::exportModel(model.value(), context, outputPath, options);
        ASSERT_FALSE(result);
        EXPECT_EQ(result.error().code, core::ErrorCode::FileWriteFailed);
        EXPECT_NE(result.error().message.find("package publication"), std::string::npos);
        EXPECT_EQ(readTextFile(outputPath / "keep.txt"), "keep");
        EXPECT_FALSE(std::filesystem::exists(outputPath / "sample.obj"));
        EXPECT_FALSE(hasStagingDirectory(directory.path()));
    }

    TEST_F(ObjModelExporterTests, SuccessfulPublicationReportsOnlyFinalPaths)
    {
        const auto model = loadModel();
        ASSERT_TRUE(model);
        ASSERT_TRUE(std::filesystem::create_directory(outputPath));
        const auto result = exportModel(model.value());
        ASSERT_TRUE(result);
        const auto& report = result.value();
        ASSERT_EQ(report.textureCount(), 1u);
        EXPECT_EQ(report.textureReport.textures[0].outputPath,
            (outputPath / "textures/100.tga").make_preferred());
        EXPECT_TRUE(std::filesystem::is_regular_file(report.textureReport.textures[0].outputPath));
        EXPECT_TRUE(std::filesystem::is_regular_file(report.objPath));
        EXPECT_TRUE(std::filesystem::is_regular_file(report.mtlPath));
        EXPECT_FALSE(hasStagingDirectory(directory.path()));
    }

    TEST_F(ObjModelExporterTests, FinalObjWriteFailureDiscardsStagedPackage)
    {
        const auto model = loaders::M2ModelLoader::loadAsset(makeChunkedM2(), makeSkin());
        ASSERT_TRUE(model);
        auto sharedIndex = std::make_shared<resource_management::AssetResourceIndex>(index);
        auto provider = std::make_shared<ObjWriteConflictProvider>(sharedIndex, directory.path());
        loaders::AssetLoadingContext context(sharedIndex, provider);
        const auto result = ObjModelExporter::exportModel(model.value(), context, outputPath, options);
        ASSERT_FALSE(result);
        EXPECT_EQ(result.error().code, core::ErrorCode::FileOpenFailed);
        EXPECT_NE(result.error().message.find("OBJ writing"), std::string::npos);
        EXPECT_EQ(context.textures().size(), 1u);
        EXPECT_FALSE(std::filesystem::exists(outputPath));
        EXPECT_FALSE(hasStagingDirectory(directory.path()));
    }
}
