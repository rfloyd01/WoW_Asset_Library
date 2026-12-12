#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>

#include "wow/core/Error.h"
#include "wow/io/BinaryFile.h"
#include "wow/exporters/ObjTextureExporter.h"

namespace wow::exporters
{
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
                        ("wow_texture_export_tests_" +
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

        void writeUint32(
            std::vector<std::byte>& data,
            std::size_t offset,
            std::uint32_t value)
        {
            for (std::size_t i = 0; i < 4; ++i)
            {
                data[offset + i] =
                    static_cast<std::byte>(
                        (value >> (i * 8)) & 0xFF);
            }
        }

        std::vector<std::byte> createBlp()
        {
            constexpr std::size_t dataOffset = 1172;
            constexpr std::size_t pixelBytes = 16;

            std::vector<std::byte> data(
                dataOffset + pixelBytes);

            // BLP2 magic.

            writeUint32(data, 0, 0x32504C42);

            // Direct content type.

            writeUint32(data, 4, 1);

            // BGRA8, 8-bit alpha, no mipmaps.

            data[8] = std::byte{ 3 };
            data[9] = std::byte{ 8 };
            data[10] = std::byte{ 8 };
            data[11] = std::byte{ 0 };

            // Width and height.

            writeUint32(data, 12, 2);
            writeUint32(data, 16, 2);

            // Base mipmap offset and size.

            writeUint32(data, 20, dataOffset);
            writeUint32(data, 84, pixelBytes);

            // Pixel 0: red, fully opaque.

            data[1172] = std::byte{ 0 };
            data[1173] = std::byte{ 0 };
            data[1174] = std::byte{ 255 };
            data[1175] = std::byte{ 255 };

            // Pixel 1: green, partially transparent.

            data[1176] = std::byte{ 0 };
            data[1177] = std::byte{ 255 };
            data[1178] = std::byte{ 0 };
            data[1179] = std::byte{ 128 };

            // Pixel 2: blue, fully transparent.

            data[1180] = std::byte{ 255 };
            data[1181] = std::byte{ 0 };
            data[1182] = std::byte{ 0 };
            data[1183] = std::byte{ 0 };

            // Pixel 3: arbitrary RGBA values.

            data[1184] = std::byte{ 30 };
            data[1185] = std::byte{ 20 };
            data[1186] = std::byte{ 10 };
            data[1187] = std::byte{ 64 };

            return data;
        }

        bool writeBytes(
            const std::filesystem::path& path,
            const std::vector<std::byte>& data)
        {
            std::ofstream output(
                path,
                std::ios::binary);

            if (!output)
            {
                return false;
            }

            output.write(
                reinterpret_cast<const char*>(
                    data.data()),
                static_cast<std::streamsize>(
                    data.size()));

            output.close();

            return static_cast<bool>(output);
        }

        ObjTextureResource createResource(
            std::uint32_t fileDataId,
            std::string_view relativePath)
        {
            ObjTextureResource resource;

            resource.reference.fileDataId =
                fileDataId;

            resource.relativePath =
                relativePath;

            return resource;
        }

        std::uint8_t byteValue(
            std::byte value)
        {
            return std::to_integer<std::uint8_t>(
                value);
        }
    }

    TEST(ObjTextureExporterTests, ExportsSingleTexture)
    {
        TemporaryDirectory directory;

        ASSERT_FALSE(directory.path().empty());

        const auto source =
            directory.path() / "source.blp";

        const auto output =
            directory.path() / "output";

        ASSERT_TRUE(
            writeBytes(source, createBlp()));

        resource_management::AssetResourceIndex index;

        ASSERT_TRUE(
            index.registerFile(100, source));

        ObjMaterialMapping mapping;

        mapping.textures.push_back(
            createResource(
                100,
                "textures/100.tga"));

        const auto result =
            ObjTextureExporter::exportTextures(
                mapping,
                index,
                output);

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value().textureCount(), 1u);

        EXPECT_TRUE(
            std::filesystem::is_regular_file(
                output / "textures/100.tga"));
    }

    TEST(ObjTextureExporterTests, ReportsTextureMetadata)
    {
        TemporaryDirectory directory;

        ASSERT_FALSE(directory.path().empty());

        const auto source =
            directory.path() / "source.blp";

        ASSERT_TRUE(
            writeBytes(source, createBlp()));

        resource_management::AssetResourceIndex index;

        ASSERT_TRUE(
            index.registerFile(100, source));

        ObjMaterialMapping mapping;

        mapping.textures.push_back(
            createResource(100, "textures/100.tga"));

        const auto result =
            ObjTextureExporter::exportTextures(
                mapping,
                index,
                directory.path() / "output");

        ASSERT_TRUE(result);

        ASSERT_EQ(result.value().textureCount(), 1u);

        const auto& texture =
            result.value().textures[0];

        EXPECT_EQ(texture.fileDataId, 100u);
        EXPECT_EQ(texture.width, 2u);
        EXPECT_EQ(texture.height, 2u);
        EXPECT_EQ(texture.sourceBytes, 1188u);
        EXPECT_EQ(texture.decodedBytes, 16u);

        EXPECT_TRUE(texture.sourcePath.is_absolute());
        EXPECT_TRUE(texture.outputPath.is_absolute());
    }

    TEST(ObjTextureExporterTests, PreservesPixelDataAndAlpha)
    {
        TemporaryDirectory directory;

        ASSERT_FALSE(directory.path().empty());

        const auto source =
            directory.path() / "source.blp";

        const auto blp = createBlp();

        ASSERT_TRUE(writeBytes(source, blp));

        resource_management::AssetResourceIndex index;

        ASSERT_TRUE(
            index.registerFile(100, source));

        ObjMaterialMapping mapping;

        mapping.textures.push_back(
            createResource(100, "100.tga"));

        const auto result =
            ObjTextureExporter::exportTextures(
                mapping,
                index,
                directory.path() / "output");

        ASSERT_TRUE(result);

        const auto tga =
            io::BinaryFile::load(
                result.value().textures[0].outputPath);

        ASSERT_TRUE(tga);

        const auto bytes = tga.value().data();

        ASSERT_GE(bytes.size(), 34u);

        // Uncompressed true-color TGA.

        EXPECT_EQ(byteValue(bytes[2]), 2u);

        // Width and height: 2 x 2.

        EXPECT_EQ(byteValue(bytes[12]), 2u);
        EXPECT_EQ(byteValue(bytes[13]), 0u);
        EXPECT_EQ(byteValue(bytes[14]), 2u);
        EXPECT_EQ(byteValue(bytes[15]), 0u);

        // 32-bit pixels.

        EXPECT_EQ(byteValue(bytes[16]), 32u);

        // Top-left image origin.

        EXPECT_NE(byteValue(bytes[17]) & 0x20, 0u);

        const std::size_t pixelOffset =
            18 + byteValue(bytes[0]);

        ASSERT_GE(bytes.size(), pixelOffset + 16);

        // Both the original BLP and generated TGA
        // store these pixels in BGRA byte order.

        for (std::size_t i = 0; i < 16; ++i)
        {
            EXPECT_EQ(
                bytes[pixelOffset + i],
                blp[1172 + i])
                << "Pixel byte index: " << i;
        }
    }

    TEST(ObjTextureExporterTests, ExportsMultipleTexturesInOrder)
    {
        TemporaryDirectory directory;

        ASSERT_FALSE(directory.path().empty());

        resource_management::AssetResourceIndex index;

        ObjMaterialMapping mapping;

        for (const std::uint32_t id : { 300u, 100u, 200u })
        {
            const auto source =
                directory.path() /
                (std::to_string(id) + ".blp");

            ASSERT_TRUE(
                writeBytes(source, createBlp()));

            ASSERT_TRUE(
                index.registerFile(id, source));

            mapping.textures.push_back(
                createResource(
                    id,
                    "textures/" +
                    std::to_string(id) + ".tga"));
        }

        const auto result =
            ObjTextureExporter::exportTextures(
                mapping,
                index,
                directory.path() / "output");

        ASSERT_TRUE(result);

        ASSERT_EQ(result.value().textureCount(), 3u);

        EXPECT_EQ(
            result.value().textures[0].fileDataId, 300u);

        EXPECT_EQ(
            result.value().textures[1].fileDataId, 100u);

        EXPECT_EQ(
            result.value().textures[2].fileDataId, 200u);

        for (const auto& texture : result.value().textures)
        {
            EXPECT_TRUE(
                std::filesystem::is_regular_file(
                    texture.outputPath));
        }
    }

    TEST(ObjTextureExporterTests, EmptyMappingProducesEmptyReport)
    {
        TemporaryDirectory directory;

        ASSERT_FALSE(directory.path().empty());

        const auto output =
            directory.path() / "output";

        const ObjMaterialMapping mapping;
        const resource_management::AssetResourceIndex index;

        const auto result =
            ObjTextureExporter::exportTextures(
                mapping,
                index,
                output);

        ASSERT_TRUE(result);

        EXPECT_TRUE(result.value().empty());

        EXPECT_FALSE(
            std::filesystem::exists(output));
    }

    TEST(ObjTextureExporterTests, RejectsEmptyOutputDirectory)
    {
        const ObjMaterialMapping mapping;
        const resource_management::AssetResourceIndex index;

        const auto result =
            ObjTextureExporter::exportTextures(
                mapping,
                index,
                {});

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidArgument);
    }

    TEST(ObjTextureExporterTests, RejectsFilenameOnlyReference)
    {
        TemporaryDirectory directory;

        ASSERT_FALSE(directory.path().empty());

        ObjTextureResource resource;

        resource.reference.filename =
            "legacy.blp";

        resource.relativePath =
            "textures/legacy.tga";

        ObjMaterialMapping mapping;

        mapping.textures.push_back(resource);

        const resource_management::AssetResourceIndex index;

        const auto result =
            ObjTextureExporter::exportTextures(
                mapping,
                index,
                directory.path() / "output");

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::UnsupportedFormat);
    }

    TEST(ObjTextureExporterTests, RejectsZeroFileDataId)
    {
        TemporaryDirectory directory;

        ASSERT_FALSE(directory.path().empty());

        ObjMaterialMapping mapping;

        mapping.textures.push_back(
            createResource(0, "textures/0.tga"));

        const resource_management::AssetResourceIndex index;

        const auto result =
            ObjTextureExporter::exportTextures(
                mapping,
                index,
                directory.path() / "output");

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::UnsupportedFormat);
    }

    TEST(ObjTextureExporterTests, RejectsUnregisteredTexture)
    {
        TemporaryDirectory directory;

        ASSERT_FALSE(directory.path().empty());

        ObjMaterialMapping mapping;

        mapping.textures.push_back(
            createResource(100, "textures/100.tga"));

        const resource_management::AssetResourceIndex index;

        const auto result =
            ObjTextureExporter::exportTextures(
                mapping,
                index,
                directory.path() / "output");

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::FileNotFound);

        EXPECT_NE(
            result.error().message.find("100"),
            std::string::npos);
    }

    TEST(ObjTextureExporterTests, RejectsMissingSourceFile)
    {
        TemporaryDirectory directory;

        ASSERT_FALSE(directory.path().empty());

        resource_management::AssetResourceIndex index;

        ASSERT_TRUE(
            index.registerFile(
                100,
                directory.path() / "missing.blp"));

        ObjMaterialMapping mapping;

        mapping.textures.push_back(
            createResource(100, "textures/100.tga"));

        const auto result =
            ObjTextureExporter::exportTextures(
                mapping,
                index,
                directory.path() / "output");

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::FileNotFound);
    }

    TEST(ObjTextureExporterTests, MissingLaterTexturePreventsAllWrites)
    {
        TemporaryDirectory directory;

        ASSERT_FALSE(directory.path().empty());

        const auto source =
            directory.path() / "source.blp";

        const auto output =
            directory.path() / "output";

        ASSERT_TRUE(
            writeBytes(source, createBlp()));

        resource_management::AssetResourceIndex index;

        ASSERT_TRUE(
            index.registerFile(100, source));

        ObjMaterialMapping mapping;

        mapping.textures.push_back(
            createResource(100, "textures/100.tga"));

        mapping.textures.push_back(
            createResource(200, "textures/200.tga"));

        const auto result =
            ObjTextureExporter::exportTextures(
                mapping,
                index,
                output);

        ASSERT_FALSE(result);

        EXPECT_FALSE(
            std::filesystem::exists(output));
    }

    TEST(ObjTextureExporterTests, RejectsDuplicateFileDataId)
    {
        TemporaryDirectory directory;

        ASSERT_FALSE(directory.path().empty());

        const auto source =
            directory.path() / "source.blp";

        ASSERT_TRUE(
            writeBytes(source, createBlp()));

        resource_management::AssetResourceIndex index;

        ASSERT_TRUE(
            index.registerFile(100, source));

        ObjMaterialMapping mapping;

        mapping.textures.push_back(
            createResource(100, "textures/first.tga"));

        mapping.textures.push_back(
            createResource(100, "textures/second.tga"));

        const auto output =
            directory.path() / "output";

        const auto result =
            ObjTextureExporter::exportTextures(
                mapping,
                index,
                output);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidData);

        EXPECT_FALSE(
            std::filesystem::exists(output));
    }

    class InvalidTextureExportPathTests
        : public ::testing::TestWithParam<std::string>
    {
    };

    TEST_P(
        InvalidTextureExportPathTests,
        RejectsInvalidDestination)
    {
        TemporaryDirectory directory;

        ASSERT_FALSE(directory.path().empty());

        const auto source =
            directory.path() / "source.blp";

        ASSERT_TRUE(
            writeBytes(source, createBlp()));

        resource_management::AssetResourceIndex index;

        ASSERT_TRUE(
            index.registerFile(100, source));

        ObjMaterialMapping mapping;

        mapping.textures.push_back(
            createResource(100, GetParam()));

        const auto output =
            directory.path() / "output";

        const auto result =
            ObjTextureExporter::exportTextures(
                mapping,
                index,
                output);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidData);

        EXPECT_FALSE(
            std::filesystem::exists(output));
    }

    INSTANTIATE_TEST_SUITE_P(
        InvalidPaths,
        InvalidTextureExportPathTests,
        ::testing::Values(
            "",
            "../100.tga",
            "textures/../100.tga",
            "/textures/100.tga",
            "C:/textures/100.tga",
            "textures\\100.tga",
            "textures//100.tga",
            "textures/./100.tga",
            "textures/100.tga/",
            "textures/100.png",
            "textures/100",
            "textures/my texture.tga",
            "textures/-100.tga",
            "textures/100\n.tga",
            "textures/#100.tga",
            "textures./100.tga"));

    class TextureDestinationConflictTests
        : public ::testing::TestWithParam<std::string>
    {
    };

    TEST_P(
        TextureDestinationConflictTests,
        RejectsConflictingDestination)
    {
        TemporaryDirectory directory;

        ASSERT_FALSE(directory.path().empty());

        const auto first =
            directory.path() / "first.blp";

        const auto second =
            directory.path() / "second.blp";

        ASSERT_TRUE(
            writeBytes(first, createBlp()));

        ASSERT_TRUE(
            writeBytes(second, createBlp()));

        resource_management::AssetResourceIndex index;

        ASSERT_TRUE(
            index.registerFile(100, first));

        ASSERT_TRUE(
            index.registerFile(200, second));

        ObjMaterialMapping mapping;

        mapping.textures.push_back(
            createResource(100, "textures/a.tga"));

        mapping.textures.push_back(
            createResource(200, GetParam()));

        const auto output =
            directory.path() / "output";

        const auto result =
            ObjTextureExporter::exportTextures(
                mapping,
                index,
                output);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidData);

        EXPECT_FALSE(
            std::filesystem::exists(output));
    }

    INSTANTIATE_TEST_SUITE_P(
        ConflictingPaths,
        TextureDestinationConflictTests,
        ::testing::Values(
            "textures/a.tga",
            "textures/A.tga",
            "TEXTURES/a.tga",
            "textures/a.tga/b.tga"));

    TEST(ObjTextureExporterTests, RejectsInvalidBlp)
    {
        TemporaryDirectory directory;

        ASSERT_FALSE(directory.path().empty());

        auto data = createBlp();

        data[0] = std::byte{ 0 };

        const auto source =
            directory.path() / "invalid.blp";

        ASSERT_TRUE(writeBytes(source, data));

        resource_management::AssetResourceIndex index;

        ASSERT_TRUE(
            index.registerFile(100, source));

        ObjMaterialMapping mapping;

        mapping.textures.push_back(
            createResource(100, "textures/100.tga"));

        const auto output =
            directory.path() / "output";

        const auto result =
            ObjTextureExporter::exportTextures(
                mapping,
                index,
                output);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidMagic);

        EXPECT_NE(
            result.error().message.find("BLP parsing"),
            std::string::npos);

        EXPECT_FALSE(
            std::filesystem::exists(output));
    }

    TEST(ObjTextureExporterTests, RejectsTruncatedBlp)
    {
        TemporaryDirectory directory;

        ASSERT_FALSE(directory.path().empty());

        auto data = createBlp();

        data.resize(1180);

        const auto source =
            directory.path() / "truncated.blp";

        ASSERT_TRUE(writeBytes(source, data));

        resource_management::AssetResourceIndex index;

        ASSERT_TRUE(
            index.registerFile(100, source));

        ObjMaterialMapping mapping;

        mapping.textures.push_back(
            createResource(100, "textures/100.tga"));

        const auto output =
            directory.path() / "output";

        const auto result =
            ObjTextureExporter::exportTextures(
                mapping,
                index,
                output);

        ASSERT_FALSE(result);

        EXPECT_NE(
            result.error().message.find("BLP parsing"),
            std::string::npos);

        EXPECT_FALSE(
            std::filesystem::exists(output));
    }

    TEST(ObjTextureExporterTests, CreatesNestedDirectories)
    {
        TemporaryDirectory directory;

        ASSERT_FALSE(directory.path().empty());

        const auto source =
            directory.path() / "source.blp";

        ASSERT_TRUE(
            writeBytes(source, createBlp()));

        resource_management::AssetResourceIndex index;

        ASSERT_TRUE(
            index.registerFile(100, source));

        ObjMaterialMapping mapping;

        mapping.textures.push_back(
            createResource(
                100,
                "textures/shared/zone/100.tga"));

        const auto output =
            directory.path() / "output";

        ASSERT_TRUE(
            ObjTextureExporter::exportTextures(
                mapping,
                index,
                output));

        EXPECT_TRUE(
            std::filesystem::is_regular_file(
                output /
                "textures/shared/zone/100.tga"));
    }

    TEST(ObjTextureExporterTests, AllowsRepeatedExport)
    {
        TemporaryDirectory directory;

        ASSERT_FALSE(directory.path().empty());

        const auto source =
            directory.path() / "source.blp";

        ASSERT_TRUE(
            writeBytes(source, createBlp()));

        resource_management::AssetResourceIndex index;

        ASSERT_TRUE(
            index.registerFile(100, source));

        ObjMaterialMapping mapping;

        mapping.textures.push_back(
            createResource(100, "textures/100.tga"));

        const auto output =
            directory.path() / "output";

        const auto first =
            ObjTextureExporter::exportTextures(
                mapping,
                index,
                output);

        const auto second =
            ObjTextureExporter::exportTextures(
                mapping,
                index,
                output);

        ASSERT_TRUE(first);
        ASSERT_TRUE(second);

        EXPECT_EQ(first.value(), second.value());
    }

    TEST(ObjTextureExporterTests, RejectsDirectoryAtDestination)
    {
        TemporaryDirectory directory;

        ASSERT_FALSE(directory.path().empty());

        const auto source =
            directory.path() / "source.blp";

        ASSERT_TRUE(
            writeBytes(source, createBlp()));

        resource_management::AssetResourceIndex index;

        ASSERT_TRUE(
            index.registerFile(100, source));

        ObjMaterialMapping mapping;

        mapping.textures.push_back(
            createResource(100, "textures/100.tga"));

        const auto output =
            directory.path() / "output";

        ASSERT_TRUE(
            std::filesystem::create_directories(
                output / "textures/100.tga"));

        const auto result =
            ObjTextureExporter::exportTextures(
                mapping,
                index,
                output);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::FileWriteFailed);
    }

    TEST(ObjTextureExporterTests, RejectsFileAtOutputDirectory)
    {
        TemporaryDirectory directory;

        ASSERT_FALSE(directory.path().empty());

        const auto source =
            directory.path() / "source.blp";

        const auto output =
            directory.path() / "output";

        ASSERT_TRUE(
            writeBytes(source, createBlp()));

        ASSERT_TRUE(
            writeBytes(output, {}));

        resource_management::AssetResourceIndex index;

        ASSERT_TRUE(
            index.registerFile(100, source));

        ObjMaterialMapping mapping;

        mapping.textures.push_back(
            createResource(100, "100.tga"));

        const auto result =
            ObjTextureExporter::exportTextures(
                mapping,
                index,
                output);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::FileWriteFailed);
    }

    TEST(ObjTextureExporterTests, RejectsOverwritingSource)
    {
        TemporaryDirectory directory;

        ASSERT_FALSE(directory.path().empty());

        // Deliberately give the BLP source a TGA extension.

        const auto source =
            directory.path() / "100.tga";

        ASSERT_TRUE(
            writeBytes(source, createBlp()));

        resource_management::AssetResourceIndex index;

        ASSERT_TRUE(
            index.registerFile(100, source));

        ObjMaterialMapping mapping;

        mapping.textures.push_back(
            createResource(100, "100.tga"));

        const auto result =
            ObjTextureExporter::exportTextures(
                mapping,
                index,
                directory.path());

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidData);

        const auto original =
            io::BinaryFile::load(source);

        ASSERT_TRUE(original);

        EXPECT_EQ(original.value().size(), 1188u);
    }

    TEST(ObjTextureExporterTests, ExportsSharedTexturesOnlyOnce)
    {
        TemporaryDirectory directory;

        ASSERT_FALSE(directory.path().empty());

        resource_management::AssetResourceIndex index;

        ObjMaterialMapping mapping;

        for (const std::uint32_t id :
        { 190374u, 190416u, 191272u })
        {
            const auto source =
                directory.path() /
                (std::to_string(id) + ".blp");

            ASSERT_TRUE(
                writeBytes(source, createBlp()));

            ASSERT_TRUE(
                index.registerFile(id, source));

            mapping.textures.push_back(
                createResource(
                    id,
                    "textures/" +
                    std::to_string(id) + ".tga"));
        }

        // Four materials referencing three unique textures.

        for (const std::size_t textureIndex :
        { 0u, 1u, 2u, 0u })
        {
            ObjMaterial material;

            material.name =
                "material_" +
                std::to_string(mapping.materials.size());

            material.diffuseTextureIndex =
                textureIndex;

            mapping.materials.push_back(material);
        }

        const auto output =
            directory.path() / "output";

        const auto result =
            ObjTextureExporter::exportTextures(
                mapping,
                index,
                output);

        ASSERT_TRUE(result);

        EXPECT_EQ(mapping.materialCount(), 4u);
        EXPECT_EQ(result.value().textureCount(), 3u);

        std::size_t fileCount = 0;

        for (const auto& entry :
            std::filesystem::recursive_directory_iterator(
                output))
        {
            if (entry.is_regular_file())
            {
                ++fileCount;
            }
        }

        EXPECT_EQ(fileCount, 3u);
    }
}