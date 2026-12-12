#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>
#include <algorithm>
#include <memory>
#include <utility>

#include "wow/loaders/AssetLoadingContext.h"
#include "wow/resource_management/FilesystemResourceProvider.h"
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


        class CountingResourceProvider final
            : public resource_management::ResourceProvider
        {
        public:

            explicit CountingResourceProvider(
                std::shared_ptr<const
                resource_management::AssetResourceIndex> index)
                : m_provider(std::move(index))
            {
            }

            [[nodiscard]]
            core::Result<resource_management::BinaryResource>
                read(
                    const assets::ResourceIdentity& identity)
                const override
            {
                ++m_readCount;

                return m_provider.read(identity);
            }

            [[nodiscard]]
            std::size_t readCount() const noexcept
            {
                return m_readCount;
            }

        private:

            resource_management::FilesystemResourceProvider
                m_provider;

            mutable std::size_t m_readCount = 0;
        };

        std::vector<std::byte> createMultiMipBlp()
        {
            auto data = createBlp();

            constexpr std::uint32_t secondMipOffset = 1188;
            constexpr std::uint32_t secondMipSize = 4;

            data.resize(secondMipOffset + secondMipSize);

            // Enable mipmaps.
            data[11] = std::byte{ 1 };

            // Second mipmap offset and size.
            writeUint32(data, 24, secondMipOffset);
            writeUint32(data, 88, secondMipSize);

            // Second mipmap: one BGRA pixel.
            data[1188] = std::byte{ 30 };
            data[1189] = std::byte{ 60 };
            data[1190] = std::byte{ 90 };
            data[1191] = std::byte{ 255 };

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

        formats::obj::ObjTextureResource createResource(
            std::uint32_t fileDataId,
            std::string_view relativePath)
        {
            formats::obj::ObjTextureResource resource;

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

        formats::obj::ObjMaterialMapping mapping;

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

        formats::obj::ObjMaterialMapping mapping;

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

        formats::obj::ObjMaterialMapping mapping;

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

        formats::obj::ObjMaterialMapping mapping;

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

        const formats::obj::ObjMaterialMapping mapping;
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
        const formats::obj::ObjMaterialMapping mapping;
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

        formats::obj::ObjTextureResource resource;

        resource.reference.filename =
            "legacy.blp";

        resource.relativePath =
            "textures/legacy.tga";

        formats::obj::ObjMaterialMapping mapping;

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

        formats::obj::ObjMaterialMapping mapping;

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

        formats::obj::ObjMaterialMapping mapping;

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

        formats::obj::ObjMaterialMapping mapping;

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

        formats::obj::ObjMaterialMapping mapping;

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

        formats::obj::ObjMaterialMapping mapping;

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

        formats::obj::ObjMaterialMapping mapping;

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
            "textures./100.tga",
            "textures/CON.tga",
            "aux/100.tga"));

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

        formats::obj::ObjMaterialMapping mapping;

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

        formats::obj::ObjMaterialMapping mapping;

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

        formats::obj::ObjMaterialMapping mapping;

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

        formats::obj::ObjMaterialMapping mapping;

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

        formats::obj::ObjMaterialMapping mapping;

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

        formats::obj::ObjMaterialMapping mapping;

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

        formats::obj::ObjMaterialMapping mapping;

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

        formats::obj::ObjMaterialMapping mapping;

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

        formats::obj::ObjMaterialMapping mapping;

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
            formats::obj::ObjMaterial material;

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


    TEST(ObjTextureExporterTests,
        RepeatedExportsReuseSharedTextureCache)
    {
        TemporaryDirectory directory;

        ASSERT_FALSE(directory.path().empty());

        const auto source =
            directory.path() / "source.blp";

        ASSERT_TRUE(writeBytes(source, createBlp()));

        auto index = std::make_shared<
            resource_management::AssetResourceIndex>();

        ASSERT_TRUE(index->registerFile(100, source));

        auto provider =
            std::make_shared<CountingResourceProvider>(
                index);

        loaders::AssetLoadingContext context(
            index, provider);

        formats::obj::ObjMaterialMapping mapping;

        mapping.textures.push_back(
            createResource(100, "textures/100.tga"));

        const auto first =
            ObjTextureExporter::exportTextures(
                mapping,
                context,
                directory.path() / "first");

        ASSERT_TRUE(first);
        EXPECT_EQ(provider->readCount(), 1u);
        EXPECT_EQ(context.textures().size(), 1u);

        const auto second =
            ObjTextureExporter::exportTextures(
                mapping,
                context,
                directory.path() / "second");

        ASSERT_TRUE(second);
        EXPECT_EQ(provider->readCount(), 1u);
        EXPECT_EQ(context.textures().size(), 1u);

        EXPECT_TRUE(std::filesystem::is_regular_file(
            directory.path() / "first/textures/100.tga"));

        EXPECT_TRUE(std::filesystem::is_regular_file(
            directory.path() / "second/textures/100.tga"));
    }

    TEST(ObjTextureExporterTests,
        ReusesPreviouslyLoadedCompleteMipChain)
    {
        TemporaryDirectory directory;

        ASSERT_FALSE(directory.path().empty());

        const auto source =
            directory.path() / "source.blp";

        ASSERT_TRUE(
            writeBytes(source, createMultiMipBlp()));

        auto index = std::make_shared<
            resource_management::AssetResourceIndex>();

        ASSERT_TRUE(index->registerFile(100, source));

        auto provider =
            std::make_shared<CountingResourceProvider>(
                index);

        loaders::AssetLoadingContext context(
            index, provider);

        const assets::ResourceIdentity identity{
            index->dataset(), 100, {}
        };

        const auto complete =
            context.textures().load(
                identity,
                loaders::TextureMipPolicy::AllMipmaps);

        ASSERT_TRUE(complete);
        ASSERT_EQ(complete.value()->mipmapCount(), 2u);

        EXPECT_EQ(provider->readCount(), 1u);

        formats::obj::ObjMaterialMapping mapping;

        mapping.textures.push_back(
            createResource(100, "100.tga"));

        const auto exported =
            ObjTextureExporter::exportTextures(
                mapping,
                context,
                directory.path() / "output");

        ASSERT_TRUE(exported);

        EXPECT_EQ(provider->readCount(), 1u);
        EXPECT_EQ(context.textures().size(), 1u);

        ASSERT_EQ(exported.value().textureCount(), 1u);

        const auto& texture =
            exported.value().textures[0];

        EXPECT_EQ(texture.width, 2u);
        EXPECT_EQ(texture.height, 2u);
        EXPECT_EQ(texture.sourceBytes, 1192u);
        EXPECT_EQ(texture.decodedBytes, 16u);
    }

    TEST(ObjTextureExporterTests,
        ExportPopulatesBaseMipCacheOnly)
    {
        TemporaryDirectory directory;

        ASSERT_FALSE(directory.path().empty());

        const auto source =
            directory.path() / "source.blp";

        ASSERT_TRUE(
            writeBytes(source, createMultiMipBlp()));

        auto index = std::make_shared<
            resource_management::AssetResourceIndex>();

        ASSERT_TRUE(index->registerFile(100, source));

        auto provider =
            std::make_shared<CountingResourceProvider>(
                index);

        loaders::AssetLoadingContext context(
            index, provider);

        formats::obj::ObjMaterialMapping mapping;

        mapping.textures.push_back(
            createResource(100, "100.tga"));

        const auto exported =
            ObjTextureExporter::exportTextures(
                mapping,
                context,
                directory.path() / "output");

        ASSERT_TRUE(exported);
        EXPECT_EQ(provider->readCount(), 1u);

        const assets::ResourceIdentity identity{
            index->dataset(), 100, {}
        };

        const auto cached =
            context.textures().load(
                identity,
                loaders::TextureMipPolicy::BaseMipOnly);

        ASSERT_TRUE(cached);

        EXPECT_EQ(cached.value()->mipmapCount(), 1u);
        EXPECT_EQ(provider->readCount(), 1u);
        EXPECT_EQ(context.textures().size(), 1u);

        ASSERT_TRUE(
            cached.value()->sourceBytes().has_value());

        EXPECT_EQ(
            *cached.value()->sourceBytes(),
            1192u);
    }

    TEST(ObjTextureExporterTests,
        CompleteMipRequestDoesNotReusePartialChain)
    {
        TemporaryDirectory directory;

        ASSERT_FALSE(directory.path().empty());

        const auto source =
            directory.path() / "source.blp";

        ASSERT_TRUE(
            writeBytes(source, createMultiMipBlp()));

        auto index = std::make_shared<
            resource_management::AssetResourceIndex>();

        ASSERT_TRUE(index->registerFile(100, source));

        auto provider =
            std::make_shared<CountingResourceProvider>(
                index);

        loaders::AssetLoadingContext context(
            index, provider);

        const assets::ResourceIdentity identity{
            index->dataset(), 100, {}
        };

        const auto partial =
            context.textures().load(
                identity,
                loaders::TextureMipPolicy::BaseMipOnly);

        ASSERT_TRUE(partial);
        ASSERT_EQ(partial.value()->mipmapCount(), 1u);

        EXPECT_EQ(provider->readCount(), 1u);

        const auto complete =
            context.textures().load(
                identity,
                loaders::TextureMipPolicy::AllMipmaps);

        ASSERT_TRUE(complete);
        ASSERT_EQ(complete.value()->mipmapCount(), 2u);

        EXPECT_EQ(provider->readCount(), 2u);
        EXPECT_NE(partial.value(), complete.value());

        // A subsequent base-mip request should prefer
        // the newly available complete chain.

        const auto reused =
            context.textures().load(
                identity,
                loaders::TextureMipPolicy::BaseMipOnly);

        ASSERT_TRUE(reused);

        EXPECT_EQ(reused.value(), complete.value());
        EXPECT_EQ(provider->readCount(), 2u);

        // Existing shared ownership remains valid.

        EXPECT_EQ(partial.value()->mipmapCount(), 1u);
    }

    TEST(ObjTextureExporterTests,
        CachedExportPreservesTextureMetadata)
    {
        TemporaryDirectory directory;

        ASSERT_FALSE(directory.path().empty());

        const auto source =
            directory.path() / "source.blp";

        ASSERT_TRUE(
            writeBytes(source, createMultiMipBlp()));

        auto index = std::make_shared<
            resource_management::AssetResourceIndex>();

        ASSERT_TRUE(index->registerFile(100, source));

        auto provider =
            std::make_shared<CountingResourceProvider>(
                index);

        loaders::AssetLoadingContext context(
            index, provider);

        formats::obj::ObjMaterialMapping mapping;

        mapping.textures.push_back(
            createResource(100, "100.tga"));

        const auto first =
            ObjTextureExporter::exportTextures(
                mapping,
                context,
                directory.path() / "first");

        const auto second =
            ObjTextureExporter::exportTextures(
                mapping,
                context,
                directory.path() / "second");

        ASSERT_TRUE(first);
        ASSERT_TRUE(second);

        ASSERT_EQ(first.value().textureCount(), 1u);
        ASSERT_EQ(second.value().textureCount(), 1u);

        EXPECT_EQ(provider->readCount(), 1u);

        const auto& a = first.value().textures[0];
        const auto& b = second.value().textures[0];

        EXPECT_EQ(a.fileDataId, b.fileDataId);
        EXPECT_EQ(a.sourcePath, b.sourcePath);
        EXPECT_EQ(a.width, b.width);
        EXPECT_EQ(a.height, b.height);
        EXPECT_EQ(a.sourceBytes, b.sourceBytes);
        EXPECT_EQ(a.decodedBytes, b.decodedBytes);

        EXPECT_EQ(b.sourceBytes, 1192u);
        EXPECT_EQ(b.decodedBytes, 16u);

        // Output paths belong to individual export
        // operations, not the cached texture.

        EXPECT_NE(a.outputPath, b.outputPath);
    }

    TEST(ObjTextureExporterTests,
        CachedAndUncachedTgaOutputsAreIdentical)
    {
        TemporaryDirectory directory;

        ASSERT_FALSE(directory.path().empty());

        const auto source =
            directory.path() / "source.blp";

        ASSERT_TRUE(
            writeBytes(source, createMultiMipBlp()));

        auto index = std::make_shared<
            resource_management::AssetResourceIndex>();

        ASSERT_TRUE(index->registerFile(100, source));

        auto provider =
            std::make_shared<CountingResourceProvider>(
                index);

        loaders::AssetLoadingContext context(
            index, provider);

        formats::obj::ObjMaterialMapping mapping;

        mapping.textures.push_back(
            createResource(100, "100.tga"));

        const auto uncached =
            ObjTextureExporter::exportTextures(
                mapping,
                context,
                directory.path() / "uncached");

        ASSERT_TRUE(uncached);
        ASSERT_EQ(uncached.value().textureCount(), 1u);

        EXPECT_EQ(provider->readCount(), 1u);

        const auto cached =
            ObjTextureExporter::exportTextures(
                mapping,
                context,
                directory.path() / "cached");

        ASSERT_TRUE(cached);
        ASSERT_EQ(cached.value().textureCount(), 1u);

        EXPECT_EQ(provider->readCount(), 1u);

        const auto firstFile =
            io::BinaryFile::load(
                uncached.value().textures[0].outputPath);

        const auto secondFile =
            io::BinaryFile::load(
                cached.value().textures[0].outputPath);

        ASSERT_TRUE(firstFile);
        ASSERT_TRUE(secondFile);

        const auto firstBytes =
            firstFile.value().data();

        const auto secondBytes =
            secondFile.value().data();

        ASSERT_EQ(
            firstBytes.size(),
            secondBytes.size());

        EXPECT_TRUE(std::equal(
            firstBytes.begin(),
            firstBytes.end(),
            secondBytes.begin(),
            secondBytes.end()));
    }

    TEST(ObjTextureExporterTests,
        ClearingContextCacheReacquiresUpdatedTexture)
    {
        TemporaryDirectory directory;

        ASSERT_FALSE(directory.path().empty());

        const auto source =
            directory.path() / "source.blp";

        auto blp = createBlp();

        ASSERT_TRUE(writeBytes(source, blp));

        auto index = std::make_shared<
            resource_management::AssetResourceIndex>();

        ASSERT_TRUE(index->registerFile(100, source));

        auto provider =
            std::make_shared<CountingResourceProvider>(
                index);

        loaders::AssetLoadingContext context(
            index, provider);

        formats::obj::ObjMaterialMapping mapping;

        mapping.textures.push_back(
            createResource(100, "100.tga"));

        const auto first =
            ObjTextureExporter::exportTextures(
                mapping,
                context,
                directory.path() / "first");

        ASSERT_TRUE(first);
        ASSERT_EQ(first.value().textureCount(), 1u);

        EXPECT_EQ(provider->readCount(), 1u);
        EXPECT_EQ(context.textures().size(), 1u);

        // Invalidate cached assets before changing
        // the source contents.

        context.clearCaches();

        EXPECT_EQ(context.textures().size(), 0u);

        // Modify the red channel of the first pixel.

        blp[1174] = std::byte{ 42 };

        ASSERT_TRUE(writeBytes(source, blp));

        const auto second =
            ObjTextureExporter::exportTextures(
                mapping,
                context,
                directory.path() / "second");

        ASSERT_TRUE(second);
        ASSERT_EQ(second.value().textureCount(), 1u);

        EXPECT_EQ(provider->readCount(), 2u);
        EXPECT_EQ(context.textures().size(), 1u);

        const auto firstFile =
            io::BinaryFile::load(
                first.value().textures[0].outputPath);

        const auto secondFile =
            io::BinaryFile::load(
                second.value().textures[0].outputPath);

        ASSERT_TRUE(firstFile);
        ASSERT_TRUE(secondFile);

        const auto firstBytes =
            firstFile.value().data();

        const auto secondBytes =
            secondFile.value().data();

        ASSERT_GE(firstBytes.size(), 34u);
        ASSERT_GE(secondBytes.size(), 34u);

        const std::size_t firstPixelOffset =
            18 + byteValue(firstBytes[0]);

        const std::size_t secondPixelOffset =
            18 + byteValue(secondBytes[0]);

        ASSERT_GE(
            firstBytes.size(),
            firstPixelOffset + 4);

        ASSERT_GE(
            secondBytes.size(),
            secondPixelOffset + 4);

        EXPECT_EQ(
            byteValue(firstBytes[firstPixelOffset + 2]),
            255u);

        EXPECT_EQ(
            byteValue(secondBytes[secondPixelOffset + 2]),
            42u);
    }

}