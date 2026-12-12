#include "wow/loaders/CachedModelLoader.h"
#include "wow/resource_management/TextureCache.h"
#include "wow/resource_management/FilesystemResourceProvider.h"
#include "IntegrationPaths.h"
#include "SnapshotCapture.h"
#include "SnapshotComparison.h"
#include "SnapshotSerializer.h"
#include "../fixtures/FilesystemFixture.h"

#include <gtest/gtest.h>
#include <exception>
#include <filesystem>
#include <sstream>
#include <string>

namespace wow::regression
{
    namespace
    {
        namespace fs = std::filesystem;

        void verifyModel(const char* stem, const char* baselineName)
        {
            const fs::path root = config::assetRoot;
            const fs::path model = std::string(stem) + ".m2";
            const fs::path manifest = std::string(stem) + ".manifest.json";
            const fs::path baseline = fs::path(config::baselineRoot) / baselineName;

            ASSERT_TRUE(fs::is_directory(root)) << "Missing asset root: " << root;
            ASSERT_TRUE(fs::is_regular_file(baseline)) << "Missing reference snapshot: " << baseline;
            ASSERT_TRUE(fs::is_regular_file(root / model)) << "Missing M2: " << root / model;
            ASSERT_TRUE(fs::is_regular_file(root / manifest)) << "Missing manifest: " << root / manifest;

            try
            {
                const auto expected = SnapshotSerializer::load(baseline);
                ASSERT_EQ(expected.modelRelativePath, model.generic_string());
                for (const auto& resource : expected.nativeResources)
                {
                    const auto path = root / resource.relativePath;
                    ASSERT_TRUE(fs::is_regular_file(path)) << "Missing native resource: " << path;
                    const auto actual = SnapshotCapture::resource(root, path,
                        resource.resourceType, resource.fileDataId);
                    ASSERT_EQ(actual, resource) << "Input mismatch: " << path;
                }

                wow::tests::fixtures::TemporaryDirectory temporary;
                ASSERT_FALSE(temporary.path().empty()) << "Cannot allocate temporary directory";
                const auto actual = SnapshotCapture::capture(root, model, manifest,
                    temporary.path() / "exports");
                const auto result = SnapshotComparison::compare(expected, actual);
                std::ostringstream diagnostics;
                for (const auto& difference : result.inputDifferences)
                    diagnostics << "Input: " << difference << '\n';
                for (const auto& difference : result.behaviorDifferences)
                    diagnostics << "Behavior: " << difference << '\n';
                for (const auto& difference : result.exportDifferences)
                    diagnostics << "Export: " << difference << '\n';
                EXPECT_TRUE(result.matches()) << diagnostics.str();
            }
            catch (const std::exception& error)
            {
                FAIL() << "Regression capture failed for " << model << ": " << error.what();
            }
        }
    }

    TEST(ModelRegressionTests, DesolaceRock01)
    {
        verifyModel("world/kalimdor/desolace/passivedoodads/rocks/desolacerock01",
            "DesolaceRock01.json");
    }

    TEST(ModelRegressionTests, SwampSorrowCanopyTree02)
    {
        verifyModel("world/azeroth/swamposorrow/passivedoodads/trees/swampsorrowcanopytree02",
            "SwampSorrowCanopyTree02.json");
    }
}

TEST(ResourceCacheIntegrationTests, RealModelAndTextureReuse)
{
    namespace fs = std::filesystem;
    using namespace wow;
    const fs::path root = wow::regression::config::assetRoot;
    const auto stem = root / "world/kalimdor/desolace/passivedoodads/rocks/desolacerock01";
    auto model = stem; model += ".m2";
    auto manifest = stem; manifest += ".manifest.json";
    auto index = std::make_shared<resource_management::AssetResourceIndex>();
    loaders::CachedModelLoader models(index);
    auto a = models.load(model, manifest, root);
    ASSERT_TRUE(a);
    const auto id = a.value()->manifest.fileDataId;
    const resource_management::AssetResourceIndex::Registration alias{id, model, "model-alias"};
    ASSERT_TRUE(index->registerBatch(std::span(&alias,1)));
    auto b = models.loadIdentity(assets::ResourceIdentity{index->dataset(),{},"model-alias"},manifest,root);
    ASSERT_TRUE(b); EXPECT_EQ(a.value(),b.value());
    EXPECT_FALSE(models.load(root / "wrong.m2",manifest,root));
    EXPECT_FALSE(models.loadIdentity({"other",id,{}},manifest,root));
    models.clear();
    auto c = models.load(model,manifest,root);
    ASSERT_TRUE(c); EXPECT_NE(a.value(),c.value());
    EXPECT_EQ(a.value()->resolvedModel.model.triangleCount(),c.value()->resolvedModel.model.triangleCount());
    ASSERT_FALSE(a.value()->manifest.textures.empty());
    const auto& texture = a.value()->manifest.textures.front();
    resource_management::TextureCache textures(index,std::make_shared<resource_management::FilesystemResourceProvider>(index));
    auto t = textures.load({index->dataset(),texture.fileDataId,{}});
    auto u = textures.load({index->dataset(),{},texture.relativePath});
    ASSERT_TRUE(t); ASSERT_TRUE(u); EXPECT_EQ(t.value(),u.value());
    textures.clear();
    auto v = textures.load({index->dataset(),texture.fileDataId,{}});
    ASSERT_TRUE(v); EXPECT_NE(t.value(),v.value());
    EXPECT_GT(t.value()->mipmapCount(),0u);
}
