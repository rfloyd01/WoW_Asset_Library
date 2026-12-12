#include "wow/assets/PreviewPolicy.h"
#include "wow/formats/m2/M2NativeData.h"
#include "wow/formats/m2/skin/SkinNativeData.h"
#include "wow/formats/m2/M2Header.h"
#include <gtest/gtest.h>
#include <algorithm>
#include "wow/formats/m2/M2Container.h"
#include "../fixtures/M2ModelFixture.h"
#include "../fixtures/FilesystemFixture.h"

#include <array>
#include <bit>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <span>
#include <string>
#include <system_error>
#include <vector>

#include "wow/core/Error.h"
#include "wow/assets/BlendMode.h"
#include "wow/assets/TextureSamplerState.h"
#include "wow/assets/TextureCoordinateBinding.h"

#include "wow/formats/m2/skin/SkinHeader.h"

#include "wow/loaders/M2ModelLoader.h"
#include "wow/loaders/M2Dependencies.h"

namespace wow::loaders
{
    using namespace wow::tests::fixtures;

    TEST(M2ModelLoaderTests, DiscoversNativeDependenciesWithoutManifest)
    {
        auto container = formats::m2::M2ContainerParser::parse(makeChunkedM2());
        ASSERT_TRUE(container);
        auto header = formats::m2::M2HeaderParser::parse(container.value().modelData());
        ASSERT_TRUE(header);
        auto skin = selectPrimarySkin(container.value(), header.value());
        ASSERT_TRUE(skin);
        EXPECT_EQ(skin.value(), 500u);
        auto textures = discoverTextureDependencies(container.value());
        ASSERT_EQ(textures.size(), 1u);
        EXPECT_EQ(textures[0].slot, 0u);
        EXPECT_EQ(textures[0].fileDataId, 100u);
    }

    TEST(M2ModelLoaderTests, RejectsMissingNativeSkinReferences)
    {
        auto container = formats::m2::M2ContainerParser::parse(makeLegacyM2());
        ASSERT_TRUE(container);
        auto header = formats::m2::M2HeaderParser::parse(container.value().modelData());
        ASSERT_TRUE(header);
        auto skin = selectPrimarySkin(container.value(), header.value());
        ASSERT_FALSE(skin);
        EXPECT_EQ(skin.error().code, core::ErrorCode::UnsupportedFormat);
    }

    TEST(M2ModelLoaderTests, ParsedLoadingResultOwnsInputs)
    {
        auto result = [] {
            auto container = formats::m2::M2ContainerParser::parse(makeChunkedM2());
            auto header = formats::m2::M2HeaderParser::parse(container.value().modelData());
            return M2ModelLoader::loadParsed(container.value(), header.value(), makeSkin());
        }();
        ASSERT_TRUE(result);
        EXPECT_EQ(result.value().model.name(), "LoaderTest");
        EXPECT_EQ(result.value().model.vertexCount(), 3u);
    }

    TEST(M2ModelLoaderTests, CommonOnlyResultOwnsInputs)
    {
        auto result = M2ModelLoader::loadAsset(makeChunkedM2(), makeSkin());
        ASSERT_TRUE(result);
        EXPECT_EQ(result.value().name(), "LoaderTest");
        EXPECT_EQ(result.value().vertexCount(), 3u);
    }

    TEST(M2ModelLoaderTests, LoadsLegacyModel)
    {
        const auto result =
            M2ModelLoader::load(
                makeLegacyM2(),
                makeSkin());

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value().model.name(),
            "LoaderTest");

        EXPECT_TRUE(
            result.value().areAllRenderBatchesResolved());
    }

    TEST(M2ModelLoaderTests, LoadsChunkedModel)
    {
        const auto result =
            M2ModelLoader::load(
                makeChunkedM2(),
                makeSkin());

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value().model.name(),
            "LoaderTest");

        EXPECT_TRUE(
            result.value().areAllRenderBatchesResolved());
    }

    TEST(M2ModelLoaderTests, PreservesGeometryCounts)
    {
        const auto result =
            M2ModelLoader::load(
                makeChunkedM2(),
                makeSkin());

        ASSERT_TRUE(result);

        const auto& model = result.value().model;

        EXPECT_EQ(model.vertexCount(), 3u);
        EXPECT_EQ(model.indexCount(), 3u);
        EXPECT_EQ(model.triangleCount(), 1u);
    }

    TEST(M2ModelLoaderTests, ResolvesTriangleLookup)
    {
        const auto result =
            M2ModelLoader::load(
                makeChunkedM2(),
                makeSkin());

        ASSERT_TRUE(result);

        const auto indices =
            result.value().model.mesh().indices();

        ASSERT_EQ(indices.size(), 3u);

        EXPECT_EQ(indices[0], 0u);
        EXPECT_EQ(indices[1], 1u);
        EXPECT_EQ(indices[2], 2u);
    }

    TEST(M2ModelLoaderTests, PreservesVertexAttributes)
    {
        const auto result =
            M2ModelLoader::load(
                makeChunkedM2(),
                makeSkin());

        ASSERT_TRUE(result);

        const auto vertices =
            result.value().model.mesh().vertices();

        ASSERT_EQ(vertices.size(), 3u);

        const math::Vector3 expectedPosition
        {
            1, 0, 0
        };

        const math::Vector3 expectedNormal
        {
            0, 0, 1
        };

        const math::Vector2 expectedUV0
        {
            1, 0
        };

        const math::Vector2 expectedUV1
        {
            0.25f, 0.75f
        };

        EXPECT_EQ(
            vertices[1].position,
            expectedPosition);

        EXPECT_EQ(
            vertices[1].normal,
            expectedNormal);

        EXPECT_EQ(
            vertices[1].textureCoordinates[0],
            expectedUV0);

        EXPECT_EQ(
            vertices[1].textureCoordinates[1],
            expectedUV1);
    }

    TEST(M2ModelLoaderTests, PreservesSectionAndBatchCounts)
    {
        const auto result =
            M2ModelLoader::load(
                makeChunkedM2(),
                makeSkin());

        ASSERT_TRUE(result);

        const auto& model = result.value().model;

        EXPECT_EQ(model.sectionCount(), 1u);
        EXPECT_EQ(model.renderBatchCount(), 1u);
        EXPECT_EQ(model.textureBindingCount(), 1u);
    }

    TEST(M2ModelLoaderTests, UsesSectionIndexInsteadOfSubmeshId)
    {
        const auto result =
            M2ModelLoader::load(
                makeChunkedM2(),
                makeSkin());

        ASSERT_TRUE(result);

        const auto& resolved = result.value();

        ASSERT_EQ(resolved.nativeSubmeshes.size(), 1u);

        EXPECT_EQ(
            resolved.nativeSubmeshes[0].submeshId,
            7u);

        EXPECT_EQ(
            resolved.model.renderBatches()[0]
            .sectionIndex,
            0u);
    }

    TEST(M2ModelLoaderTests, MatchesNativeBounds)
    {
        const auto result =
            M2ModelLoader::load(
                makeChunkedM2(),
                makeSkin());

        ASSERT_TRUE(result);

        EXPECT_TRUE(
            result.value().boundsMatchNativeHeader());
    }

    TEST(M2ModelLoaderTests, ResolvesLegacyTextureFilename)
    {
        const auto result =
            M2ModelLoader::load(
                makeLegacyM2(),
                makeSkin());

        ASSERT_TRUE(result);

        const auto& resolved = result.value();

        ASSERT_EQ(resolved.textureCount(), 1u);

        const auto& reference =
            resolved.resolvedTextures[0].reference;

        EXPECT_FALSE(reference.hasFileDataId());

        EXPECT_EQ(
            reference.filename,
            "world/test/sample.blp");
    }

    TEST(M2ModelLoaderTests, ResolvesChunkedTextureFileId)
    {
        const auto result =
            M2ModelLoader::load(
                makeChunkedM2(),
                makeSkin());

        ASSERT_TRUE(result);

        const auto& resolved = result.value();

        ASSERT_EQ(resolved.textureCount(), 1u);

        EXPECT_EQ(
            resolved.resolvedTextures[0]
            .reference.fileDataId,
            100u);

        ASSERT_EQ(
            resolved.nativeTextureFileIds.size(),
            1u);

        EXPECT_EQ(
            resolved.nativeTextureFileIds[0],
            100u);
    }

    TEST(M2ModelLoaderTests, ResolvesMaterialState)
    {
        const auto result =
            M2ModelLoader::load(
                makeChunkedM2(),
                makeSkin());

        ASSERT_TRUE(result);

        const auto batches =
            result.value().model.renderBatches();

        ASSERT_EQ(batches.size(), 1u);

        EXPECT_EQ(result.value().model.materials()[batches[0].materialIndex].state.blendMode, assets::BlendMode::Masked);

        EXPECT_TRUE(result.value().model.materials()[batches[0].materialIndex].state.twoSided);
    }

    TEST(M2ModelLoaderTests, ResolvesShaderSelection)
    {
        const auto result =
            M2ModelLoader::load(
                makeChunkedM2(),
                makeSkin());

        ASSERT_TRUE(result);

        const auto& batches =
            result.value().resolvedRenderBatches;

        ASSERT_EQ(batches.size(), 1u);

        EXPECT_EQ(
            batches[0].shaderSelection.vertexShader,
            wow::rendering::m2::M2VertexShader::Diffuse_T1);

        EXPECT_EQ(
            batches[0].shaderSelection.pixelShader,
            wow::rendering::m2::M2PixelShader::Combiners_Mod);
    }

    TEST(M2ModelLoaderTests, ResolvesTextureBinding)
    {
        const auto result =
            M2ModelLoader::load(
                makeChunkedM2(),
                makeSkin());

        ASSERT_TRUE(result);

        const auto batches =
            result.value().model.renderBatches();

        ASSERT_EQ(batches.size(), 1u);
        ASSERT_EQ(result.value().model.materials()[batches[0].materialIndex].textureBindingCount(), 1u);

        const auto& binding =
            result.value().model.materials()[batches[0].materialIndex].textureBindings[0];

        EXPECT_EQ(
            binding.reference.fileDataId,
            100u);

        EXPECT_EQ(
            binding.coordinates.source,
            assets::TextureCoordinateSource::UV0);

        EXPECT_EQ(
            binding.sampler.addressU,
            assets::TextureAddressMode::Repeat);

        EXPECT_EQ(
            binding.sampler.addressV,
            assets::TextureAddressMode::Repeat);

        EXPECT_TRUE(assets::PreviewPolicy::effectiveUsage(result.value().model.materials()[batches[0].materialIndex], binding).rgb);
        EXPECT_TRUE(assets::PreviewPolicy::effectiveUsage(result.value().model.materials()[batches[0].materialIndex], binding).alpha);
    }

    TEST(M2ModelLoaderTests, LegacyAndChunkedGeometryMatch)
    {
        const auto legacy =
            M2ModelLoader::load(
                makeLegacyM2(),
                makeSkin());

        const auto chunked =
            M2ModelLoader::load(
                makeChunkedM2(),
                makeSkin());

        ASSERT_TRUE(legacy);
        ASSERT_TRUE(chunked);

        const auto& first =
            legacy.value().model.mesh();

        const auto& second =
            chunked.value().model.mesh();

        ASSERT_EQ(
            first.vertexCount(),
            second.vertexCount());

        ASSERT_EQ(
            first.indexCount(),
            second.indexCount());

        for (std::size_t i = 0;
            i < first.vertexCount();
            ++i)
        {
            EXPECT_EQ(
                first.vertices()[i],
                second.vertices()[i]);
        }

        for (std::size_t i = 0;
            i < first.indexCount();
            ++i)
        {
            EXPECT_EQ(
                first.indices()[i],
                second.indices()[i]);
        }
    }

    TEST(M2ModelLoaderTests, OwnsDataAfterBinaryInputsAreDestroyed)
    {
        const auto result = []
            {
                const auto m2 = makeChunkedM2();
                const auto skin = makeSkin();

                return M2ModelLoader::load(m2, skin);
            }();

        ASSERT_TRUE(result);

        const auto& resolved = result.value();

        EXPECT_EQ(
            resolved.model.name(),
            "LoaderTest");

        EXPECT_EQ(resolved.model.vertexCount(), 3u);
        EXPECT_EQ(resolved.model.triangleCount(), 1u);

        ASSERT_EQ(resolved.textureCount(), 1u);

        EXPECT_EQ(
            resolved.resolvedTextures[0]
            .reference.fileDataId,
            100u);

        EXPECT_TRUE(
            resolved.areAllRenderBatchesResolved());
    }

    TEST(M2ModelLoaderTests, RejectsEmptyM2)
    {
        const auto result =
            M2ModelLoader::load(
                Bytes{},
                makeSkin());

        ASSERT_FALSE(result);

        EXPECT_NE(
            result.error().message.find(
                "M2 container parsing"),
            std::string::npos);
    }

    TEST(M2ModelLoaderTests, RejectsInvalidM2Magic)
    {
        auto m2 = makeLegacyM2();

        writeMagic(m2, 0, "FAIL");

        const auto result =
            M2ModelLoader::load(m2, makeSkin());

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidMagic);
    }

    TEST(M2ModelLoaderTests, RejectsUnsupportedM2Version)
    {
        auto m2 = makeLegacyM2();

        writeUInt32(m2, 4, 999);

        const auto result =
            M2ModelLoader::load(m2, makeSkin());

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::UnsupportedVersion);

        EXPECT_NE(
            result.error().message.find(
                "M2 header parsing"),
            std::string::npos);
    }

    TEST(M2ModelLoaderTests, RejectsInvalidVertexArrayOffset)
    {
        auto m2 = makeLegacyM2();

        writeUInt32(m2, 64, 10000);

        const auto result =
            M2ModelLoader::load(m2, makeSkin());

        ASSERT_FALSE(result);

        EXPECT_NE(
            result.error().message.find(
                "M2 header parsing"),
            std::string::npos);
    }

    TEST(M2ModelLoaderTests, RejectsInvalidTextureFilenameOffset)
    {
        auto m2 = makeLegacyM2();

        writeUInt32(
            m2,
            M2TextureOffset + 12,
            10000);

        const auto result =
            M2ModelLoader::load(m2, makeSkin());

        ASSERT_FALSE(result);

        EXPECT_NE(
            result.error().message.find(
                "M2 texture parsing"),
            std::string::npos);
    }

    TEST(M2ModelLoaderTests, RejectsTruncatedChunkedM2)
    {
        auto m2 = makeChunkedM2();

        m2.pop_back();

        const auto result =
            M2ModelLoader::load(m2, makeSkin());

        ASSERT_FALSE(result);

        EXPECT_NE(
            result.error().message.find(
                "M2 container parsing"),
            std::string::npos);
    }

    TEST(M2ModelLoaderTests, RejectsEmptySkin)
    {
        const auto result =
            M2ModelLoader::load(
                makeChunkedM2(),
                Bytes{});

        ASSERT_FALSE(result);

        EXPECT_NE(
            result.error().message.find(
                "SKIN header parsing"),
            std::string::npos);
    }

    TEST(M2ModelLoaderTests, RejectsInvalidSkinMagic)
    {
        auto skin = makeSkin();

        writeMagic(skin, 0, "FAIL");

        const auto result =
            M2ModelLoader::load(
                makeChunkedM2(),
                skin);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidMagic);
    }

    TEST(M2ModelLoaderTests, RejectsInvalidSkinArrayOffset)
    {
        auto skin = makeSkin();

        writeUInt32(skin, 8, 10000);

        const auto result =
            M2ModelLoader::load(
                makeChunkedM2(),
                skin);

        ASSERT_FALSE(result);

        EXPECT_NE(
            result.error().message.find(
                "SKIN header parsing"),
            std::string::npos);
    }

    TEST(M2ModelLoaderTests, RejectsInvalidRawTriangleIndex)
    {
        auto skin = makeSkin();

        writeUInt16(
            skin,
            SkinIndicesOffset,
            99);

        const auto result =
            M2ModelLoader::load(
                makeChunkedM2(),
                skin);

        ASSERT_FALSE(result);

        EXPECT_NE(
            result.error().message.find(
                "SKIN topology parsing"),
            std::string::npos);
    }

    TEST(M2ModelLoaderTests, RejectsIncompleteTriangle)
    {
        auto skin = makeSkin();

        writeUInt32(skin, 12, 2);

        const auto result =
            M2ModelLoader::load(
                makeChunkedM2(),
                skin);

        ASSERT_FALSE(result);

        EXPECT_NE(
            result.error().message.find(
                "SKIN topology parsing"),
            std::string::npos);
    }

    TEST(M2ModelLoaderTests, RejectsInvalidM2VertexReference)
    {
        auto skin = makeSkin();

        writeUInt16(
            skin,
            SkinLookupOffset,
            99);

        const auto result =
            M2ModelLoader::load(
                makeChunkedM2(),
                skin);

        ASSERT_FALSE(result);

        EXPECT_NE(
            result.error().message.find(
                "M2 mesh assembly"),
            std::string::npos);
    }

    TEST(M2ModelLoaderTests, RejectsInvalidSectionRange)
    {
        auto skin = makeSkin();

        writeUInt16(
            skin,
            SkinSubmeshOffset + 10,
            6);

        const auto result =
            M2ModelLoader::load(
                makeChunkedM2(),
                skin);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::OutOfBounds);

        EXPECT_NE(
            result.error().message.find(
                "M2 section assembly"),
            std::string::npos);
    }

    TEST(M2ModelLoaderTests, RejectsInvalidBatchSection)
    {
        auto skin = makeSkin();

        writeUInt16(
            skin,
            SkinUnitOffset + 4,
            99);

        const auto result =
            M2ModelLoader::load(
                makeChunkedM2(),
                skin);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::OutOfBounds);
    }

    TEST(M2ModelLoaderTests, RejectsInvalidBatchMaterial)
    {
        auto skin = makeSkin();

        writeUInt16(
            skin,
            SkinUnitOffset + 10,
            99);

        const auto result =
            M2ModelLoader::load(
                makeChunkedM2(),
                skin);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::OutOfBounds);
    }

    TEST(M2ModelLoaderTests, RejectsInvalidTextureLookup)
    {
        auto m2 = makeLegacyM2();

        writeUInt16(
            m2,
            M2LookupOffset,
            99);

        const auto result =
            M2ModelLoader::load(
                m2,
                makeSkin());

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::OutOfBounds);
    }

    TEST(M2ModelLoaderTests, PreservesNestedAssemblyContext)
    {
        auto skin = makeSkin();

        writeUInt16(
            skin,
            SkinUnitOffset + 16,
            99);

        const auto result =
            M2ModelLoader::load(
                makeChunkedM2(),
                skin);

        ASSERT_FALSE(result);

        const auto& message =
            result.error().message;

        EXPECT_NE(
            message.find("M2 model assembly"),
            std::string::npos);

        EXPECT_NE(
            message.find("M2 render batch resolution"),
            std::string::npos);

        EXPECT_NE(
            message.find("batch 0"),
            std::string::npos);
    }

    TEST(M2ModelLoaderTests, AllowsUnknownShader)
    {
        auto skin = makeSkin();

        writeUInt16(
            skin,
            SkinUnitOffset + 2,
            0x8024);

        const auto result =
            M2ModelLoader::load(
                makeChunkedM2(),
                skin);

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value().model.triangleCount(),
            1u);

        EXPECT_EQ(
            result.value().unresolvedBatchCount(),
            1u);

        EXPECT_FALSE(
            result.value().areAllRenderBatchesResolved());
    }

    TEST(M2ModelLoaderTests, AllowsUnknownBlendMode)
    {
        auto m2 = makeLegacyM2();

        writeUInt16(
            m2,
            M2MaterialOffset + 2,
            255);

        const auto result =
            M2ModelLoader::load(
                m2,
                makeSkin());

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value().unresolvedBatchCount(),
            1u);
    }


    TEST(M2ModelLoaderTests, LoadsModelFromFilesystem)
    {
        const TemporaryDirectory directory;

        ASSERT_FALSE(directory.path().empty());

        const auto m2Path =
            directory.path() / "model.m2";

        const auto skinPath =
            directory.path() / "model00.skin";

        ASSERT_TRUE(
            writeFile(m2Path, makeChunkedM2()));

        ASSERT_TRUE(
            writeFile(skinPath, makeSkin()));

        const auto result =
            M2ModelLoader::load(m2Path, skinPath);

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value().model.name(),
            "LoaderTest");

        EXPECT_EQ(
            result.value().model.triangleCount(),
            1u);

        EXPECT_TRUE(
            result.value().areAllRenderBatchesResolved());
    }

    TEST(M2ModelLoaderTests, RejectsMissingM2File)
    {
        const TemporaryDirectory directory;

        ASSERT_FALSE(directory.path().empty());

        const auto m2Path =
            directory.path() / "missing.m2";

        const auto skinPath =
            directory.path() / "model00.skin";

        ASSERT_TRUE(
            writeFile(skinPath, makeSkin()));

        const auto result =
            M2ModelLoader::load(m2Path, skinPath);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::FileNotFound);

        EXPECT_NE(
            result.error().message.find(
                "M2 file loading"),
            std::string::npos);
    }

    TEST(M2ModelLoaderTests, RejectsMissingSkinFile)
    {
        const TemporaryDirectory directory;

        ASSERT_FALSE(directory.path().empty());

        const auto m2Path =
            directory.path() / "model.m2";

        const auto skinPath =
            directory.path() / "missing.skin";

        ASSERT_TRUE(
            writeFile(m2Path, makeChunkedM2()));

        const auto result =
            M2ModelLoader::load(m2Path, skinPath);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::FileNotFound);

        EXPECT_NE(
            result.error().message.find(
                "SKIN file loading"),
            std::string::npos);
    }

    TEST(M2ModelLoaderTests, PropagatesInvalidFileContents)
    {
        const TemporaryDirectory directory;

        ASSERT_FALSE(directory.path().empty());

        const auto m2Path =
            directory.path() / "model.m2";

        const auto skinPath =
            directory.path() / "model00.skin";

        auto m2 = makeLegacyM2();

        writeMagic(m2, 0, "FAIL");

        ASSERT_TRUE(writeFile(m2Path, m2));
        ASSERT_TRUE(writeFile(skinPath, makeSkin()));

        const auto result =
            M2ModelLoader::load(m2Path, skinPath);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidMagic);

        EXPECT_NE(
            result.error().message.find(
                "M2 container parsing"),
            std::string::npos);
    }

    TEST(M2ModelLoaderTests, ParsedContainerMatchesBorrowedInput)
    {
        for (const auto& m2 : {makeLegacyM2(), makeChunkedM2()})
        {
            const auto skin = makeSkin();
            const auto container = formats::m2::M2ContainerParser::parse(m2);
            ASSERT_TRUE(container);
            const auto direct = M2ModelLoader::load(m2, skin);
            const auto reused = M2ModelLoader::load(container.value(), skin);
            ASSERT_TRUE(direct);
            ASSERT_TRUE(reused);
            const auto& a = direct.value();
            const auto& b = reused.value();
            EXPECT_EQ(a.model.name(), b.model.name());
            EXPECT_EQ(a.model.vertexCount(), b.model.vertexCount());
            EXPECT_EQ(a.model.indexCount(), b.model.indexCount());
            EXPECT_EQ(a.model.sectionCount(), b.model.sectionCount());
            EXPECT_EQ(a.model.renderBatchCount(), b.model.renderBatchCount());
            EXPECT_EQ(a.textureCount(), b.textureCount());
            EXPECT_EQ(a.nativeTextureFileIds, b.nativeTextureFileIds);
            EXPECT_EQ(a.areAllRenderBatchesResolved(), b.areAllRenderBatchesResolved());
            EXPECT_TRUE(std::ranges::equal(a.model.mesh().indices(), b.model.mesh().indices()));
            const auto av = a.model.mesh().vertices();
            const auto bv = b.model.mesh().vertices();
            ASSERT_EQ(av.size(), bv.size());
            for (std::size_t i = 0; i < av.size(); ++i)
            {
                EXPECT_EQ(av[i].position, bv[i].position);
                EXPECT_EQ(av[i].normal, bv[i].normal);
                EXPECT_EQ(av[i].textureCoordinates[0], bv[i].textureCoordinates[0]);
                EXPECT_EQ(av[i].textureCoordinates[1], bv[i].textureCoordinates[1]);
            }
        }
    }


    TEST(M2ModelLoaderTests, HeaderDiagnosticsUseOriginalFileCoordinates)
    {
        auto legacy = makeLegacyM2();
        auto chunked = makeChunkedM2();
        writeUInt32(legacy, 4, 999);
        writeUInt32(chunked, 12, 999);
        const auto native = formats::m2::M2HeaderParser::parse(legacy);
        const auto a = M2ModelLoader::load(legacy, makeSkin());
        const auto b = M2ModelLoader::load(chunked, makeSkin());
        ASSERT_FALSE(native); ASSERT_FALSE(a); ASSERT_FALSE(b);
        EXPECT_EQ(native.error().offset, 4u);
        EXPECT_EQ(a.error().offset, 4u);
        EXPECT_EQ(b.error().offset, 12u);
        EXPECT_EQ(a.error().code, b.error().code);
        EXPECT_EQ(a.error().message, b.error().message);
    }

    TEST(M2ModelLoaderTests, TextureDiagnosticsAreRebasedExactlyOnce)
    {
        auto legacy = makeLegacyM2();
        auto chunked = makeChunkedM2();
        writeUInt32(legacy, M2TextureOffset + 12, 10000);
        writeUInt32(chunked, 8 + M2TextureOffset + 12, 10000);
        const auto a = M2ModelLoader::load(legacy, makeSkin());
        const auto b = M2ModelLoader::load(chunked, makeSkin());
        ASSERT_FALSE(a); ASSERT_FALSE(b);
        EXPECT_EQ(a.error().offset, 10000u);
        EXPECT_EQ(b.error().offset, 10008u);
        EXPECT_EQ(a.error().code, b.error().code);
        EXPECT_EQ(a.error().message, b.error().message);
    }

    TEST(M2ModelLoaderTests, SkinTopologyDiagnosticsRemainSkinRelative)
    {
        auto skin = makeSkin();
        writeUInt16(skin, SkinIndicesOffset, 99);
        const auto a = M2ModelLoader::load(makeLegacyM2(), skin);
        const auto b = M2ModelLoader::load(makeChunkedM2(), skin);
        ASSERT_FALSE(a); ASSERT_FALSE(b);
        EXPECT_EQ(a.error().offset, SkinIndicesOffset);
        EXPECT_EQ(b.error().offset, SkinIndicesOffset);
        EXPECT_EQ(a.error().code, b.error().code);
        EXPECT_EQ(a.error().message, b.error().message);
    }

}

namespace wow::loaders
{
    TEST(NativeParsingTests, OwnsSupportedM2Records)
    {
        auto container = formats::m2::M2ContainerParser::parseOwned(makeChunkedM2());
        ASSERT_TRUE(container);
        auto native = formats::m2::parseM2NativeData(container.value());
        ASSERT_TRUE(native);
        EXPECT_EQ(native.value().vertices.size(), 3u);
        EXPECT_EQ(native.value().materials.size(), native.value().header.materials.count);
    }
    TEST(NativeParsingTests, OwnsSupportedSkinRecords)
    {
        auto native = formats::m2::skin::parseSkinNativeData(makeSkin());
        ASSERT_TRUE(native);
        EXPECT_EQ(native.value().topology.triangleCount(), 1u);
        EXPECT_EQ(native.value().submeshes.size(), native.value().header.submeshes.count);
    }
    TEST(NativeParsingTests, RejectsEmptySkin)
    {
        EXPECT_FALSE(formats::m2::skin::parseSkinNativeData({}));
    }
}
