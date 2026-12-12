#include <gtest/gtest.h>
#include "../fixtures/M2ModelFixture.h"
#include "../fixtures/FilesystemFixture.h"
#include "wow/sources/wowexport/WowExportModelLoader.h"
#include "wow/loaders/M2ModelLoader.h"
#include "wow/core/Error.h"
#include <algorithm>
#include <initializer_list>
#include <string_view>

namespace wow::loaders
{
    using namespace wow::tests::fixtures;
    namespace
    {
        using namespace wow::tests::fixtures;
        using core::ErrorCode;

        Bytes makeModel(std::initializer_list<std::uint32_t> skins,
                        std::uint32_t texture = 100,
                        std::uint32_t profiles = 1)
        {
            auto native = makeLegacyM2();
            writeUInt32(native, 68, profiles);
            Bytes result;
            appendChunk(result, "MD21", native);
            if (skins.size() != 0)
            {
                Bytes ids(skins.size() * 4);
                std::size_t offset = 0;
                for (auto id : skins)
                {
                    writeUInt32(ids, offset, id);
                    offset += 4;
                }
                appendChunk(result, "SFID", ids);
            }
            Bytes ids(4);
            writeUInt32(ids, 0, texture);
            appendChunk(result, "TXID", ids);
            return result;
        }

        constexpr auto texture = R"({"fileDataID":100,"file":"sample.blp"})";
        constexpr auto skin = R"({"fileDataID":500,"file":"model00.skin"})";
        constexpr auto extraTexture = R"({"fileDataID":101,"file":"extra.blp"})";
        constexpr auto extraSkin = R"({"fileDataID":501,"file":"model01.skin"})";

        class WowExportModelLoaderTests : public ::testing::Test
        {
        protected:
            TemporaryDirectory directory;
            std::filesystem::path m2Path, skinPath, manifestPath;

            void SetUp() override
            {
                ASSERT_FALSE(directory.path().empty());
                m2Path = directory.path() / "model.m2";
                skinPath = directory.path() / "model00.skin";
                manifestPath = directory.path() / "model.manifest.json";
                ASSERT_TRUE(writeFile(m2Path, makeChunkedM2()));
                ASSERT_TRUE(writeFile(skinPath, makeSkin()));
                ASSERT_TRUE(writeManifest());
            }

            bool writeText(std::string_view text)
            {
                return writeFile(manifestPath, std::as_bytes(
                    std::span<const char>(text.data(), text.size())));
            }

            bool writeManifest(std::string textures = texture,
                               std::string skins = skin,
                               std::string lods = "")
            {
                return writeText("{\"fileDataID\":900,\"textures\":[" + textures +
                    "],\"skins\":[" + skins + "],\"lodSkins\":[" + lods + "]}");
            }

            auto load() const
            {
                return WowExportModelLoader::load(m2Path, manifestPath, directory.path());
            }

            void expectFailure(ErrorCode code, std::string_view context)
            {
                const auto result = load();
                ASSERT_FALSE(result);
                EXPECT_EQ(result.error().code, code);
                EXPECT_NE(result.error().message.find(context), std::string::npos);
            }
        };
    }

    TEST_F(WowExportModelLoaderTests, LoadsModelFromManifest)
    {
        const auto r = load(); ASSERT_TRUE(r);
        EXPECT_EQ(r.value().resolvedModel.model.name(), "LoaderTest");
        EXPECT_EQ(r.value().resolvedModel.model.triangleCount(), 1u);
        EXPECT_TRUE(r.value().resolvedModel.areAllRenderBatchesResolved());
    }
    TEST_F(WowExportModelLoaderTests, SelectsPrimaryNativeSkin)
    {
        ASSERT_TRUE(writeFile(m2Path, makeModel({500,501},100,2)));
        ASSERT_TRUE(writeManifest(texture, std::string(skin)+","+extraSkin));
        const auto r = load(); ASSERT_TRUE(r);
        EXPECT_EQ(r.value().skinFileDataId, 500u);
    }
    TEST_F(WowExportModelLoaderTests, PreservesManifest)
    {
        const auto r = load(); ASSERT_TRUE(r);
        EXPECT_EQ(r.value().manifest.fileDataId, 900u);
        EXPECT_EQ(r.value().manifest.resourceCount(), 2u);
        EXPECT_EQ(r.value().manifest.textures.at(0).fileDataId, 100u);
    }
    TEST_F(WowExportModelLoaderTests, PreservesResourceIndex)
    {
        const auto r = load(); ASSERT_TRUE(r);
        EXPECT_EQ(r.value().resourceIndex->size(), 3u);
        EXPECT_TRUE(r.value().resourceIndex->contains(900));
        EXPECT_TRUE(r.value().resourceIndex->contains(100));
        EXPECT_TRUE(r.value().resourceIndex->contains(500));
    }
    TEST_F(WowExportModelLoaderTests, PreservesSourcePaths)
    {
        const auto r = load(); ASSERT_TRUE(r);
        EXPECT_TRUE(std::filesystem::equivalent(r.value().m2Path,m2Path));
        EXPECT_TRUE(std::filesystem::equivalent(r.value().skinPath,skinPath));
    }
    TEST_F(WowExportModelLoaderTests, PreservesPrimarySkinFileDataId)
    {
        const auto r = load(); ASSERT_TRUE(r);
        EXPECT_EQ(r.value().skinFileDataId,500u);
    }
    TEST_F(WowExportModelLoaderTests, MatchesExplicitModelLoading)
    {
        const auto r = load(); const auto e = M2ModelLoader::load(m2Path,skinPath);
        ASSERT_TRUE(r); ASSERT_TRUE(e);
        const auto& a = r.value().resolvedModel.model;
        const auto& b = e.value().model;
        EXPECT_EQ(a.name(),b.name());
        EXPECT_TRUE(std::ranges::equal(a.mesh().vertices(),b.mesh().vertices()));
        EXPECT_TRUE(std::ranges::equal(a.mesh().indices(),b.mesh().indices()));
        EXPECT_TRUE(std::ranges::equal(a.sections(),b.sections()));
        EXPECT_TRUE(std::ranges::equal(a.renderBatches(),b.renderBatches()));
        EXPECT_TRUE(std::ranges::equal(a.materials(),b.materials()));
    }
    TEST_F(WowExportModelLoaderTests, FindsNativeTextureAfterExtraManifestEntry)
    {
        ASSERT_TRUE(writeManifest(std::string(extraTexture)+","+texture));
        const auto r = load(); ASSERT_TRUE(r);
        EXPECT_EQ(r.value().resolvedModel.nativeTextureFileIds.at(0),100u);
        EXPECT_EQ(r.value().resolvedModel.resolvedTextures.at(0).reference.fileDataId,100u);
    }
    TEST_F(WowExportModelLoaderTests, SupportsReorderedManifestSkins)
    {
        ASSERT_TRUE(writeFile(m2Path,makeModel({500,501},100,2)));
        ASSERT_TRUE(writeManifest(texture,std::string(extraSkin)+","+skin));
        const auto r = load(); ASSERT_TRUE(r);
        EXPECT_EQ(r.value().skinFileDataId,500u);
    }
    TEST_F(WowExportModelLoaderTests, AllowsAdditionalManifestResources)
    {
        ASSERT_TRUE(writeManifest(std::string(texture)+","+extraTexture));
        const auto r = load(); ASSERT_TRUE(r);
        EXPECT_EQ(r.value().resourceIndex->size(),4u);
    }
    TEST_F(WowExportModelLoaderTests, AllowsMissingPhysicalTextures)
    {
        const auto r = load(); ASSERT_TRUE(r);
        EXPECT_TRUE(r.value().resourceIndex->find(100));
        EXPECT_FALSE(r.value().resourceIndex->resolve(100));
    }
    TEST_F(WowExportModelLoaderTests, AllowsMissingUnusedLodSkin)
    {
        ASSERT_TRUE(writeFile(m2Path,makeModel({500,501})));
        ASSERT_TRUE(writeManifest(texture,skin,extraSkin));
        const auto r = load(); ASSERT_TRUE(r);
        EXPECT_FALSE(r.value().resourceIndex->resolve(501));
    }
    TEST_F(WowExportModelLoaderTests, AllowsZeroTextureFileDataId)
    {
        ASSERT_TRUE(writeFile(m2Path,makeModel({500},0)));
        ASSERT_TRUE(writeManifest(""));
        const auto r = load(); ASSERT_TRUE(r);
        EXPECT_EQ(r.value().resolvedModel.nativeTextureFileIds.at(0),0u);
        EXPECT_FALSE(r.value().resolvedModel.resolvedTextures.at(0).reference.hasFileDataId());
    }
    TEST_F(WowExportModelLoaderTests, RejectsZeroSkinProfiles)
    {
        ASSERT_TRUE(writeFile(m2Path,makeModel({500},100,0)));
        expectFailure(ErrorCode::InvalidData,"primary SKIN selection");
    }
    TEST_F(WowExportModelLoaderTests, RejectsMissingSfid)
    {
        ASSERT_TRUE(writeFile(m2Path,makeModel({})));
        expectFailure(ErrorCode::UnsupportedFormat,"primary SKIN selection");
    }
    TEST_F(WowExportModelLoaderTests, RejectsInsufficientSfidCount)
    {
        ASSERT_TRUE(writeFile(m2Path,makeModel({500},100,2)));
        expectFailure(ErrorCode::InvalidData,"primary SKIN selection");
    }
    TEST_F(WowExportModelLoaderTests, RejectsZeroPrimarySkinId)
    {
        ASSERT_TRUE(writeFile(m2Path,makeModel({0})));
        expectFailure(ErrorCode::InvalidData,"primary SKIN selection");
    }
    TEST_F(WowExportModelLoaderTests, RejectsMissingPrimarySkinReference)
    {
        ASSERT_TRUE(writeManifest(texture,""));
        expectFailure(ErrorCode::InvalidData,"primary SKIN selection");
    }
    TEST_F(WowExportModelLoaderTests, RejectsPrimarySkinInTextureCollection)
    {
        ASSERT_TRUE(writeManifest(std::string(texture)+","+skin,""));
        expectFailure(ErrorCode::InvalidData,"primary SKIN selection");
    }
    TEST_F(WowExportModelLoaderTests, RejectsPrimarySkinInLodCollection)
    {
        ASSERT_TRUE(writeManifest(texture,"",skin));
        expectFailure(ErrorCode::InvalidData,"primary SKIN selection");
    }
    TEST_F(WowExportModelLoaderTests, RejectsMissingNativeTextureReference)
    {
        ASSERT_TRUE(writeManifest(""));
        expectFailure(ErrorCode::InvalidData,"texture dependency validation");
    }
    TEST_F(WowExportModelLoaderTests, RejectsNativeTextureInSkinCollection)
    {
        ASSERT_TRUE(writeManifest("",std::string(skin)+","+texture));
        expectFailure(ErrorCode::InvalidData,"texture dependency validation");
    }
    TEST_F(WowExportModelLoaderTests, RejectsConflictingManifestResources)
    {
        ASSERT_TRUE(writeManifest(std::string(texture)+R"(,{"fileDataID":100,"file":"other.blp"})"));
        const auto r = load(); ASSERT_FALSE(r);
        EXPECT_EQ(r.error().code,ErrorCode::InvalidData);
    }
    TEST_F(WowExportModelLoaderTests, RejectsEmptyM2Path)
    {
        m2Path.clear(); expectFailure(ErrorCode::InvalidArgument,"M2 path");
    }
    TEST_F(WowExportModelLoaderTests, RejectsMissingManifest)
    {
        ASSERT_TRUE(std::filesystem::remove(manifestPath));
        expectFailure(ErrorCode::FileNotFound,"manifest loading");
    }
    TEST_F(WowExportModelLoaderTests, RejectsInvalidManifest)
    {
        ASSERT_TRUE(writeText("{"));
        expectFailure(ErrorCode::InvalidData,"manifest loading");
    }
    TEST_F(WowExportModelLoaderTests, RejectsMissingM2)
    {
        ASSERT_TRUE(std::filesystem::remove(m2Path));
        expectFailure(ErrorCode::FileNotFound,"M2 file loading");
    }
    TEST_F(WowExportModelLoaderTests, RejectsInvalidM2Container)
    {
        auto data = makeChunkedM2(); writeMagic(data,0,"FAIL");
        ASSERT_TRUE(writeFile(m2Path,data));
        expectFailure(ErrorCode::InvalidMagic,"M2 container parsing");
    }
    TEST_F(WowExportModelLoaderTests, RejectsInvalidM2Header)
    {
        auto data = makeChunkedM2(); writeUInt32(data,8+4,999);
        ASSERT_TRUE(writeFile(m2Path,data));
        expectFailure(ErrorCode::UnsupportedVersion,"M2 header parsing");
    }
    TEST_F(WowExportModelLoaderTests, RejectsMissingPrimarySkinFile)
    {
        ASSERT_TRUE(std::filesystem::remove(skinPath));
        expectFailure(ErrorCode::FileNotFound,"primary SKIN resolution");
    }
    TEST_F(WowExportModelLoaderTests, RejectsInvalidSkinFile)
    {
        auto data = makeSkin(); writeMagic(data,0,"FAIL");
        ASSERT_TRUE(writeFile(skinPath,data));
        expectFailure(ErrorCode::InvalidMagic,"SKIN header parsing");
    }
    TEST_F(WowExportModelLoaderTests, RejectsInvalidModelAssembly)
    {
        auto data = makeSkin(); writeUInt16(data,SkinSubmeshOffset+10,6);
        ASSERT_TRUE(writeFile(skinPath,data));
        expectFailure(ErrorCode::OutOfBounds,"M2 section assembly");
    }
    TEST_F(WowExportModelLoaderTests, PreservesErrorContext)
    {
        auto data = makeSkin(); writeUInt16(data,SkinUnitOffset+16,99);
        ASSERT_TRUE(writeFile(skinPath,data));
        const auto r = load(); ASSERT_FALSE(r);
        for (auto context : {"Model loading [model assembly]", "M2 model assembly", "M2 render batch resolution", "batch 0"})
            EXPECT_NE(r.error().message.find(context),std::string::npos);
    }

    TEST_F(WowExportModelLoaderTests, HeaderDiagnosticUsesChunkedFileOffset)
    {
        auto data = makeChunkedM2();
        writeUInt32(data, 12, 999);
        ASSERT_TRUE(writeFile(m2Path, data));
        const auto result = load();
        ASSERT_FALSE(result);
        EXPECT_EQ(result.error().code, ErrorCode::UnsupportedVersion);
        EXPECT_EQ(result.error().offset, 12u);
    }

    TEST_F(WowExportModelLoaderTests, SkinDiagnosticIsNotRebased)
    {
        auto data = makeSkin();
        writeMagic(data, 0, "FAIL");
        ASSERT_TRUE(writeFile(skinPath, data));
        const auto result = load();
        ASSERT_FALSE(result);
        EXPECT_EQ(result.error().code, ErrorCode::InvalidMagic);
        EXPECT_EQ(result.error().offset, 0u);
    }

}

namespace wow::loaders
{
    TEST_F(WowExportModelLoaderTests, SharesCallerIndexAcrossLoads)
    {
        auto index = std::make_shared<resource_management::AssetResourceIndex>();
        auto first = WowExportModelLoader::load(m2Path, manifestPath, directory.path(), index);
        ASSERT_TRUE(first);
        auto second = WowExportModelLoader::load(m2Path, manifestPath, directory.path(), index);
        ASSERT_TRUE(second);
        EXPECT_EQ(first.value().resourceIndex.get(), index.get());
        EXPECT_EQ(second.value().resourceIndex.get(), index.get());
        index.reset();
        EXPECT_EQ(first.value().resourceIndex->size(), 3u);
    }
}
