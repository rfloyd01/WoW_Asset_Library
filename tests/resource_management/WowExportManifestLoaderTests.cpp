#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>
#include <string_view>
#include <system_error>

#include "wow/core/Error.h"
#include "wow/sources/wowexport/WowExportManifestLoader.h"

namespace wow::resource_management
{
    namespace
    {
        const std::string RockManifest = R"json(
        {
            "fileDataID": 201610,
            "textures": [
                {
                    "fileDataID": 201609,
                    "file": "desolacerock01.blp"
                }
            ],
            "skins": [
                {
                    "fileDataID": 507026,
                    "file": "desolacerock0100.skin"
                }
            ],
            "lodSkins": []
        }
        )json";

        const std::string TreeManifest = R"json(
        {
            "fileDataID": 190419,
            "textures": [
                {
                    "fileDataID": 190374,
                    "file": "..\\plants\\swampcanopytree01_trunk.blp"
                },
                {
                    "fileDataID": 190416,
                    "file": "swampcanopytree01_canopy.blp"
                },
                {
                    "fileDataID": 191272,
                    "file": "..\\..\\..\\..\\environment\\doodad\\swampofsorrows\\canopytrees\\texture\\justin\\swampcanopytree01_vines.blp"
                }
            ],
            "skins": [
                {
                    "fileDataID": 494860,
                    "file": "swampsorrowcanopytree0200.skin"
                }
            ],
            "lodSkins": []
        }
        )json";

        std::filesystem::path exportRoot()
        {
            auto path =
                std::filesystem::absolute(
                    "synthetic_exports")
                .lexically_normal();

            path.make_preferred();

            return path;
        }

        std::filesystem::path rockPath()
        {
            return exportRoot() /
                "world/kalimdor/desolace/rocks/"
                "desolacerock01.manifest.json";
        }

        std::filesystem::path treePath()
        {
            return exportRoot() /
                "world/azeroth/swampofsorrows/trees/"
                "swampsorrowcanopytree02.manifest.json";
        }

        std::filesystem::path normalized(
            std::filesystem::path path)
        {
            path = path.lexically_normal();

            path.make_preferred();

            return path;
        }

        std::string replaceOnce(
            std::string text,
            std::string_view original,
            std::string_view replacement)
        {
            const auto position =
                text.find(original);

            if (position == std::string::npos)
            {
                ADD_FAILURE()
                    << "Test replacement not found: "
                    << original;

                return text;
            }

            text.replace(
                position,
                original.size(),
                replacement);

            return text;
        }

        void expectInvalidJson(
            std::string_view json)
        {
            const auto result =
                WowExportManifestLoader::parse(
                    json,
                    rockPath(),
                    exportRoot());

            ASSERT_FALSE(result);

            EXPECT_EQ(
                result.error().code,
                core::ErrorCode::InvalidData);
        }
    }

    TEST(WowExportManifestLoaderTests, ParsesRockManifest)
    {
        const auto result =
            WowExportManifestLoader::parse(
                RockManifest,
                rockPath(),
                exportRoot());

        ASSERT_TRUE(result);

        const auto& manifest = result.value();

        EXPECT_EQ(manifest.fileDataId, 201610u);
        EXPECT_EQ(manifest.textureCount(), 1u);
        EXPECT_EQ(manifest.skinCount(), 1u);
        EXPECT_EQ(manifest.lodSkinCount(), 0u);
        EXPECT_EQ(manifest.resourceCount(), 2u);
    }

    TEST(WowExportManifestLoaderTests, ParsesTreeManifest)
    {
        const auto result =
            WowExportManifestLoader::parse(
                TreeManifest,
                treePath(),
                exportRoot());

        ASSERT_TRUE(result);

        const auto& manifest = result.value();

        EXPECT_EQ(manifest.fileDataId, 190419u);
        EXPECT_EQ(manifest.textureCount(), 3u);
        EXPECT_EQ(manifest.skinCount(), 1u);
        EXPECT_EQ(manifest.lodSkinCount(), 0u);
        EXPECT_EQ(manifest.resourceCount(), 4u);
    }

    TEST(WowExportManifestLoaderTests, PreservesManifestPath)
    {
        const auto result =
            WowExportManifestLoader::parse(
                RockManifest,
                rockPath(),
                exportRoot());

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value().manifestPath,
            normalized(rockPath()));
    }

    TEST(WowExportManifestLoaderTests, PreservesTextureOrder)
    {
        const auto result =
            WowExportManifestLoader::parse(
                TreeManifest,
                treePath(),
                exportRoot());

        ASSERT_TRUE(result);

        const auto& textures =
            result.value().textures;

        ASSERT_EQ(textures.size(), 3u);

        EXPECT_EQ(textures[0].fileDataId, 190374u);
        EXPECT_EQ(textures[1].fileDataId, 190416u);
        EXPECT_EQ(textures[2].fileDataId, 191272u);
    }

    TEST(WowExportManifestLoaderTests, PreservesSkinReference)
    {
        const auto result =
            WowExportManifestLoader::parse(
                RockManifest,
                rockPath(),
                exportRoot());

        ASSERT_TRUE(result);

        const auto& skin =
            result.value().skins[0];

        EXPECT_EQ(skin.fileDataId, 507026u);

        EXPECT_EQ(
            skin.relativePath,
            "desolacerock0100.skin");

        EXPECT_EQ(
            skin.physicalPath,
            normalized(
                rockPath().parent_path() /
                "desolacerock0100.skin"));
    }

    TEST(WowExportManifestLoaderTests, SupportsLodSkins)
    {
        const auto json =
            replaceOnce(
                RockManifest,
                "\"lodSkins\": []",
                R"json("lodSkins": [
                    {
                        "fileDataID": 900,
                        "file": "rock_lod.skin"
                    }
                ])json");

        const auto result =
            WowExportManifestLoader::parse(
                json,
                rockPath(),
                exportRoot());

        ASSERT_TRUE(result);

        ASSERT_EQ(result.value().lodSkinCount(), 1u);

        EXPECT_EQ(
            result.value().lodSkins[0].fileDataId,
            900u);
    }

    TEST(WowExportManifestLoaderTests, AllowsEmptyCollections)
    {
        const auto result =
            WowExportManifestLoader::parse(
                R"json({
                    "fileDataID": 100,
                    "textures": [],
                    "skins": [],
                    "lodSkins": []
                })json",
                rockPath(),
                exportRoot());

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value().resourceCount(), 0u);
    }

    TEST(WowExportManifestLoaderTests, IgnoresUnknownProperties)
    {
        const auto json =
            replaceOnce(
                RockManifest,
                "\"fileDataID\": 201610,",
                R"json(
                    "fileDataID": 201610,
                    "futureProperty": {
                        "enabled": true
                    },
                )json");

        EXPECT_TRUE(
            WowExportManifestLoader::parse(
                json,
                rockPath(),
                exportRoot()));
    }

    TEST(WowExportManifestLoaderTests, ResolvesSameDirectoryTexture)
    {
        const auto result =
            WowExportManifestLoader::parse(
                RockManifest,
                rockPath(),
                exportRoot());

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value().textures[0].physicalPath,
            normalized(
                rockPath().parent_path() /
                "desolacerock01.blp"));
    }

    TEST(WowExportManifestLoaderTests, PreservesOriginalRelativePath)
    {
        const auto result =
            WowExportManifestLoader::parse(
                TreeManifest,
                treePath(),
                exportRoot());

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value().textures[0].relativePath,
            "..\\plants\\swampcanopytree01_trunk.blp");
    }

    TEST(WowExportManifestLoaderTests, ResolvesSiblingDirectory)
    {
        const auto result =
            WowExportManifestLoader::parse(
                TreeManifest,
                treePath(),
                exportRoot());

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value().textures[0].physicalPath,
            normalized(
                treePath().parent_path().parent_path() /
                "plants/swampcanopytree01_trunk.blp"));
    }

    TEST(WowExportManifestLoaderTests, ResolvesDeepParentTraversal)
    {
        const auto result =
            WowExportManifestLoader::parse(
                TreeManifest,
                treePath(),
                exportRoot());

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value().textures[2].physicalPath,
            normalized(
                exportRoot() /
                "environment/doodad/swampofsorrows/"
                "canopytrees/texture/justin/"
                "swampcanopytree01_vines.blp"));
    }

    TEST(WowExportManifestLoaderTests, SupportsForwardSlashes)
    {
        const auto json =
            replaceOnce(
                RockManifest,
                "desolacerock01.blp",
                "textures/rock.blp");

        const auto result =
            WowExportManifestLoader::parse(
                json,
                rockPath(),
                exportRoot());

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value().textures[0].physicalPath,
            normalized(
                rockPath().parent_path() /
                "textures/rock.blp"));
    }

    TEST(WowExportManifestLoaderTests, SupportsSpacesInPaths)
    {
        const auto json =
            replaceOnce(
                RockManifest,
                "desolacerock01.blp",
                "shared textures/rock texture.blp");

        EXPECT_TRUE(
            WowExportManifestLoader::parse(
                json,
                rockPath(),
                exportRoot()));
    }

    TEST(WowExportManifestLoaderTests, AcceptsMissingPhysicalResources)
    {
        const auto result =
            WowExportManifestLoader::parse(
                RockManifest,
                rockPath(),
                exportRoot());

        ASSERT_TRUE(result);

        EXPECT_TRUE(
            result.value().textures[0]
            .physicalPath.is_absolute());
    }

    TEST(WowExportManifestLoaderTests, RejectsManifestOutsideRoot)
    {
        const auto result =
            WowExportManifestLoader::parse(
                RockManifest,
                exportRoot().parent_path() /
                "outside.manifest.json",
                exportRoot());

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidArgument);
    }

    TEST(WowExportManifestLoaderTests, RejectsEmptyManifestPath)
    {
        const auto result =
            WowExportManifestLoader::parse(
                RockManifest,
                {},
                exportRoot());

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidArgument);
    }

    TEST(WowExportManifestLoaderTests, RejectsEmptyExportRoot)
    {
        const auto result =
            WowExportManifestLoader::parse(
                RockManifest,
                rockPath(),
                {});

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidArgument);
    }

    class InvalidManifestJsonTests
        : public ::testing::TestWithParam<std::string>
    {
    };

    TEST_P(InvalidManifestJsonTests, RejectsInvalidManifest)
    {
        expectInvalidJson(GetParam());
    }

    INSTANTIATE_TEST_SUITE_P(
        InvalidJson,
        InvalidManifestJsonTests,
        ::testing::Values(
            "",
            "{",
            "[]",
            "null",
            "123",
            "true",
            "{}",
            R"({"fileDataID":100})",
            R"({"fileDataID":100,"textures":[]})",
            R"({"fileDataID":100,"textures":[],"skins":[]})",
            R"({"fileDataID":100,"textures":null,"skins":[],"lodSkins":[]})",
            R"({"fileDataID":100,"textures":{},"skins":[],"lodSkins":[]})",
            R"({"fileDataID":100,"textures":[],"skins":1,"lodSkins":[]})",
            R"({"fileDataID":100,"textures":[],"skins":[],"lodSkins":false})",
            R"({"fileDataID":100,"textures":[null],"skins":[],"lodSkins":[]})",
            R"({"fileDataID":100,"textures":[{}],"skins":[],"lodSkins":[]})",
            R"({"fileDataID":100,"textures":[{"fileDataID":200}],"skins":[],"lodSkins":[]})",
            R"({"fileDataID":100,"textures":[{"file":"rock.blp"}],"skins":[],"lodSkins":[]})",
            R"({"fileDataID":100,"textures":[{"fileDataID":200,"file":123}],"skins":[],"lodSkins":[]})"));

    class InvalidManifestIdTests
        : public ::testing::TestWithParam<std::string>
    {
    };

    TEST_P(InvalidManifestIdTests, RejectsInvalidModelId)
    {
        const auto json =
            replaceOnce(
                RockManifest,
                "201610",
                GetParam());

        expectInvalidJson(json);
    }

    TEST_P(InvalidManifestIdTests, RejectsInvalidResourceId)
    {
        const auto json =
            replaceOnce(
                RockManifest,
                "201609",
                GetParam());

        expectInvalidJson(json);
    }

    INSTANTIATE_TEST_SUITE_P(
        InvalidIds,
        InvalidManifestIdTests,
        ::testing::Values(
            "0",
            "-1",
            "4294967296",
            "18446744073709551615",
            "1.5",
            "100.0",
            "\"100\"",
            "null",
            "true"));

    TEST(WowExportManifestLoaderTests, AcceptsMaximumFileDataId)
    {
        const auto json =
            replaceOnce(
                RockManifest,
                "201610",
                "4294967295");

        const auto result =
            WowExportManifestLoader::parse(
                json,
                rockPath(),
                exportRoot());

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value().fileDataId,
            4294967295u);
    }

    class InvalidManifestPathTests
        : public ::testing::TestWithParam<std::string>
    {
    };

    TEST_P(InvalidManifestPathTests, RejectsInvalidResourcePath)
    {
        const auto json =
            replaceOnce(
                RockManifest,
                "desolacerock01.blp",
                GetParam());

        expectInvalidJson(json);
    }

    INSTANTIATE_TEST_SUITE_P(
        InvalidPaths,
        InvalidManifestPathTests,
        ::testing::Values(
            "",
            "/absolute/rock.blp",
            "C:/exports/rock.blp",
            "C:rock.blp",
            "//server/share/rock.blp",
            "../../../../../outside.blp",
            "../../../../../../outside.blp",
            "../../../../..",
            ".",
            "..",
            "textures/",
            "textures/.",
            "textures/..",
            "rock\\u0000.blp",
            "rock\\n.blp",
            "rock\\t.blp"));

    TEST(WowExportManifestLoaderTests, RegistersRockResources)
    {
        const auto manifest =
            WowExportManifestLoader::parse(
                RockManifest,
                rockPath(),
                exportRoot());

        ASSERT_TRUE(manifest);

        AssetResourceIndex index;

        ASSERT_TRUE(
            WowExportManifestLoader::registerResources(
                manifest.value(),
                index));

        EXPECT_EQ(index.size(), 2u);

        EXPECT_TRUE(index.contains(201609));
        EXPECT_TRUE(index.contains(507026));

        // The owning model isn't automatically registered.

        EXPECT_FALSE(index.contains(201610));
    }

    TEST(WowExportManifestLoaderTests, RegistersTreeResources)
    {
        const auto manifest =
            WowExportManifestLoader::parse(
                TreeManifest,
                treePath(),
                exportRoot());

        ASSERT_TRUE(manifest);

        AssetResourceIndex index;

        ASSERT_TRUE(
            WowExportManifestLoader::registerResources(
                manifest.value(),
                index));

        EXPECT_EQ(index.size(), 4u);

        EXPECT_TRUE(index.contains(190374));
        EXPECT_TRUE(index.contains(190416));
        EXPECT_TRUE(index.contains(191272));
        EXPECT_TRUE(index.contains(494860));
    }

    TEST(WowExportManifestLoaderTests, RegistersMultipleManifests)
    {
        const auto rock =
            WowExportManifestLoader::parse(
                RockManifest,
                rockPath(),
                exportRoot());

        const auto tree =
            WowExportManifestLoader::parse(
                TreeManifest,
                treePath(),
                exportRoot());

        ASSERT_TRUE(rock);
        ASSERT_TRUE(tree);

        AssetResourceIndex index;

        ASSERT_TRUE(
            WowExportManifestLoader::registerResources(
                rock.value(),
                index));

        ASSERT_TRUE(
            WowExportManifestLoader::registerResources(
                tree.value(),
                index));

        EXPECT_EQ(index.size(), 6u);
    }

    TEST(WowExportManifestLoaderTests, RegistrationIsIdempotent)
    {
        const auto manifest =
            WowExportManifestLoader::parse(
                TreeManifest,
                treePath(),
                exportRoot());

        ASSERT_TRUE(manifest);

        AssetResourceIndex index;

        ASSERT_TRUE(
            WowExportManifestLoader::registerResources(
                manifest.value(),
                index));

        ASSERT_TRUE(
            WowExportManifestLoader::registerResources(
                manifest.value(),
                index));

        EXPECT_EQ(index.size(), 4u);
    }

    TEST(WowExportManifestLoaderTests, RegistersResolvedPhysicalPaths)
    {
        const auto manifest =
            WowExportManifestLoader::parse(
                TreeManifest,
                treePath(),
                exportRoot());

        ASSERT_TRUE(manifest);

        AssetResourceIndex index;

        ASSERT_TRUE(
            WowExportManifestLoader::registerResources(
                manifest.value(),
                index));

        const auto path = index.find(190374);

        ASSERT_TRUE(path);

        EXPECT_EQ(
            path.value(),
            manifest.value().textures[0].physicalPath);
    }

    TEST(WowExportManifestLoaderTests, ConflictPreservesOriginalIndex)
    {
        const auto manifest =
            WowExportManifestLoader::parse(
                TreeManifest,
                treePath(),
                exportRoot());

        ASSERT_TRUE(manifest);

        AssetResourceIndex index;

        ASSERT_TRUE(
            index.registerFile(
                191272,
                exportRoot() / "conflicting.blp"));

        const auto result =
            WowExportManifestLoader::registerResources(
                manifest.value(),
                index);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidData);

        EXPECT_EQ(index.size(), 1u);

        EXPECT_FALSE(index.contains(190374));
        EXPECT_FALSE(index.contains(190416));
        EXPECT_FALSE(index.contains(494860));

        const auto original = index.find(191272);

        ASSERT_TRUE(original);

        EXPECT_EQ(
            original.value(),
            normalized(
                exportRoot() / "conflicting.blp"));
    }

    TEST(WowExportManifestLoaderTests, ConflictBetweenCollectionsIsAtomic)
    {
        auto manifest =
            WowExportManifestLoader::parse(
                RockManifest,
                rockPath(),
                exportRoot());

        ASSERT_TRUE(manifest);

        manifest.value().skins[0].fileDataId =
            201609;

        AssetResourceIndex index;

        const auto result =
            WowExportManifestLoader::registerResources(
                manifest.value(),
                index);

        ASSERT_FALSE(result);

        EXPECT_TRUE(index.empty());
    }

    TEST(WowExportManifestLoaderTests, RegistersLodSkinResources)
    {
        auto manifest =
            WowExportManifestLoader::parse(
                RockManifest,
                rockPath(),
                exportRoot());

        ASSERT_TRUE(manifest);

        manifest.value().lodSkins.push_back({
            900,
            "rock_lod.skin",
            rockPath().parent_path() / "rock_lod.skin"
            });

        AssetResourceIndex index;

        ASSERT_TRUE(
            WowExportManifestLoader::registerResources(
                manifest.value(),
                index));

        EXPECT_EQ(index.size(), 3u);
        EXPECT_TRUE(index.contains(900));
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
                        ("wow_manifest_tests_" +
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

        bool writeFile(
            const std::filesystem::path& path,
            std::string_view text)
        {
            std::ofstream output(
                path,
                std::ios::binary);

            if (!output)
            {
                return false;
            }

            output << text;

            output.close();

            return static_cast<bool>(output);
        }
    }

    TEST(WowExportManifestLoaderTests, LoadsManifestFile)
    {
        TemporaryDirectory directory;

        ASSERT_FALSE(directory.path().empty());

        const auto path =
            directory.path() / "rock.manifest.json";

        ASSERT_TRUE(writeFile(path, RockManifest));

        const auto result =
            WowExportManifestLoader::load(
                path,
                directory.path());

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value().fileDataId, 201610u);
        EXPECT_EQ(result.value().resourceCount(), 2u);
    }

    TEST(WowExportManifestLoaderTests, LoadMatchesParse)
    {
        TemporaryDirectory directory;

        ASSERT_FALSE(directory.path().empty());

        const auto path =
            directory.path() / "rock.manifest.json";

        ASSERT_TRUE(writeFile(path, RockManifest));

        const auto loaded =
            WowExportManifestLoader::load(
                path,
                directory.path());

        const auto parsed =
            WowExportManifestLoader::parse(
                RockManifest,
                path,
                directory.path());

        ASSERT_TRUE(loaded);
        ASSERT_TRUE(parsed);

        EXPECT_EQ(loaded.value(), parsed.value());
    }

    TEST(WowExportManifestLoaderTests, RejectsMissingManifestFile)
    {
        TemporaryDirectory directory;

        ASSERT_FALSE(directory.path().empty());

        const auto result =
            WowExportManifestLoader::load(
                directory.path() / "missing.json",
                directory.path());

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::FileNotFound);
    }

    TEST(WowExportManifestLoaderTests, RejectsEmptyManifestFile)
    {
        TemporaryDirectory directory;

        ASSERT_FALSE(directory.path().empty());

        const auto path =
            directory.path() / "empty.json";

        ASSERT_TRUE(writeFile(path, ""));

        const auto result =
            WowExportManifestLoader::load(
                path,
                directory.path());

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidData);
    }

    TEST(WowExportManifestLoaderTests, ResolvesRegisteredPhysicalTexture)
    {
        TemporaryDirectory directory;

        ASSERT_FALSE(directory.path().empty());

        const auto manifestPath =
            directory.path() / "rock.manifest.json";

        const auto texturePath =
            directory.path() / "desolacerock01.blp";

        ASSERT_TRUE(
            writeFile(manifestPath, RockManifest));

        ASSERT_TRUE(
            writeFile(texturePath, "Synthetic BLP"));

        const auto manifest =
            WowExportManifestLoader::load(
                manifestPath,
                directory.path());

        ASSERT_TRUE(manifest);

        AssetResourceIndex index;

        ASSERT_TRUE(
            WowExportManifestLoader::registerResources(
                manifest.value(),
                index));

        const auto texture = index.resolve(201609);

        ASSERT_TRUE(texture);

        EXPECT_EQ(
            texture.value(),
            normalized(texturePath));

        // The SKIN dependency is registered but missing.

        EXPECT_TRUE(index.contains(507026));
        EXPECT_FALSE(index.resolve(507026));
    }
}
namespace wow::resource_management {
TEST(WowExportManifestLoaderTests, PrimaryModelRegistrationIsAtomic)
{
    WowExportManifest manifest;
    manifest.fileDataId = 10;
    manifest.textures.push_back({11, "a.blp", "a.blp"});
    AssetResourceIndex index;
    ASSERT_TRUE(index.registerFile(11, "other.blp"));
    EXPECT_FALSE(WowExportManifestLoader::registerResources(manifest, index, "model.m2"));
    EXPECT_FALSE(index.contains(10));
    index.clear();
    ASSERT_TRUE(WowExportManifestLoader::registerResources(manifest, index, "model.m2"));
    EXPECT_TRUE(index.contains(10)); EXPECT_EQ(index.size(), 2u);
}
}

#include "wow/sources/wowexport/ManifestDependencies.h"

TEST(ManifestDependenciesTests, CategoriesRemainIndependent)
{
    using namespace wow::sources::wowexport;
    WowExportManifest manifest;
    manifest.textures.push_back({11, {}, {}});
    manifest.skins.push_back({22, {}, {}});
    manifest.lodSkins.push_back({33, {}, {}});
    const ManifestDependencies index(manifest);
    EXPECT_TRUE(index.contains(DependencyCategory::Texture, 11));
    EXPECT_TRUE(index.contains(DependencyCategory::PrimarySkin, 22));
    EXPECT_TRUE(index.contains(DependencyCategory::LodSkin, 33));
    EXPECT_FALSE(index.contains(DependencyCategory::PrimarySkin, 33));
    EXPECT_FALSE(index.contains(DependencyCategory::Texture, 22));
    EXPECT_FALSE(index.contains(DependencyCategory::LodSkin, 11));
}

TEST(ManifestDependenciesTests, SnapshotSurvivesManifestChanges)
{
    using namespace wow::sources::wowexport;
    WowExportManifest manifest;
    manifest.textures.push_back({42, {}, {}});
    manifest.textures.push_back({42, {}, {}});
    const ManifestDependencies index(manifest);
    manifest.textures.clear();
    EXPECT_TRUE(index.contains(DependencyCategory::Texture, 42));
    EXPECT_FALSE(index.contains(DependencyCategory::PrimarySkin, 42));
    EXPECT_FALSE(index.contains(DependencyCategory::Texture, 0));
}
