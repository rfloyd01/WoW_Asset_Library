#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>
#include <system_error>

#include "wow/core/Error.h"
#include "wow/resource_management/AssetResourceIndex.h"

namespace wow::resource_management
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
                        ("wow_resource_index_tests_" +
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

        std::filesystem::path normalized(
            const std::filesystem::path& path)
        {
            auto result =
                std::filesystem::absolute(path)
                .lexically_normal();

            result.make_preferred();

            return result;
        }

        bool createFile(
            const std::filesystem::path& path)
        {
            std::ofstream output(
                path,
                std::ios::binary);

            if (!output)
            {
                return false;
            }

            output << "Test asset resource";

            output.close();

            return static_cast<bool>(output);
        }
    }

    TEST(AssetResourceIndexTests, InitiallyEmpty)
    {
        const AssetResourceIndex index;

        EXPECT_TRUE(index.empty());
        EXPECT_EQ(index.size(), 0u);
        EXPECT_FALSE(index.contains(100));
    }

    TEST(AssetResourceIndexTests, RegistersResource)
    {
        AssetResourceIndex index;

        ASSERT_TRUE(
            index.registerFile(100, "texture.blp"));

        EXPECT_FALSE(index.empty());
        EXPECT_EQ(index.size(), 1u);
        EXPECT_TRUE(index.contains(100));
    }

    TEST(AssetResourceIndexTests, RegistersMultipleResources)
    {
        AssetResourceIndex index;

        ASSERT_TRUE(
            index.registerFile(100, "texture.blp"));

        ASSERT_TRUE(
            index.registerFile(200, "model.m2"));

        ASSERT_TRUE(
            index.registerFile(300, "model00.skin"));

        EXPECT_EQ(index.size(), 3u);

        EXPECT_TRUE(index.contains(100));
        EXPECT_TRUE(index.contains(200));
        EXPECT_TRUE(index.contains(300));
    }

    TEST(AssetResourceIndexTests, FindsRegisteredPath)
    {
        AssetResourceIndex index;

        const std::filesystem::path path =
            "textures/texture.blp";

        ASSERT_TRUE(index.registerFile(100, path));

        const auto result = index.find(100);

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value(),
            normalized(path));
    }

    TEST(AssetResourceIndexTests, RejectsZeroFileDataId)
    {
        AssetResourceIndex index;

        const auto result =
            index.registerFile(0, "texture.blp");

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidArgument);

        EXPECT_TRUE(index.empty());
    }

    TEST(AssetResourceIndexTests, RejectsEmptyPath)
    {
        AssetResourceIndex index;

        const auto result =
            index.registerFile(100, {});

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidArgument);

        EXPECT_TRUE(index.empty());
    }

    TEST(AssetResourceIndexTests, FindRejectsZeroFileDataId)
    {
        const AssetResourceIndex index;

        const auto result = index.find(0);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidArgument);
    }

    TEST(AssetResourceIndexTests, FindRejectsUnknownFileDataId)
    {
        const AssetResourceIndex index;

        const auto result = index.find(100);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::FileNotFound);
    }

    TEST(AssetResourceIndexTests, StoresAbsolutePath)
    {
        AssetResourceIndex index;

        ASSERT_TRUE(
            index.registerFile(
                100,
                "textures/texture.blp"));

        const auto result = index.find(100);

        ASSERT_TRUE(result);

        EXPECT_TRUE(result.value().is_absolute());
    }

    TEST(AssetResourceIndexTests, NormalizesCurrentDirectory)
    {
        AssetResourceIndex index;

        ASSERT_TRUE(
            index.registerFile(
                100,
                "textures/./texture.blp"));

        const auto result = index.find(100);

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value(),
            normalized("textures/texture.blp"));
    }

    TEST(AssetResourceIndexTests, NormalizesParentDirectory)
    {
        AssetResourceIndex index;

        ASSERT_TRUE(
            index.registerFile(
                100,
                "models/../textures/texture.blp"));

        const auto result = index.find(100);

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value(),
            normalized("textures/texture.blp"));
    }

    TEST(AssetResourceIndexTests, RelativeAndAbsolutePathsMatch)
    {
        AssetResourceIndex index;

        const std::filesystem::path relativePath =
            "textures/texture.blp";

        ASSERT_TRUE(
            index.registerFile(
                100,
                relativePath));

        ASSERT_TRUE(
            index.registerFile(
                100,
                normalized(relativePath)));

        EXPECT_EQ(index.size(), 1u);
    }

    TEST(AssetResourceIndexTests, DuplicateRegistrationIsIdempotent)
    {
        AssetResourceIndex index;

        ASSERT_TRUE(
            index.registerFile(100, "texture.blp"));

        ASSERT_TRUE(
            index.registerFile(100, "texture.blp"));

        EXPECT_EQ(index.size(), 1u);
    }

    TEST(AssetResourceIndexTests, EquivalentPathsAreIdempotent)
    {
        AssetResourceIndex index;

        ASSERT_TRUE(
            index.registerFile(
                100,
                "textures/texture.blp"));

        ASSERT_TRUE(
            index.registerFile(
                100,
                "models/../textures/texture.blp"));

        EXPECT_EQ(index.size(), 1u);
    }

    TEST(AssetResourceIndexTests, RejectsConflictingPathForSameId)
    {
        AssetResourceIndex index;

        ASSERT_TRUE(
            index.registerFile(100, "first.blp"));

        const auto result =
            index.registerFile(100, "second.blp");

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidData);

        EXPECT_EQ(index.size(), 1u);
    }

    TEST(AssetResourceIndexTests, RejectsConflictingIdForSamePath)
    {
        AssetResourceIndex index;

        ASSERT_TRUE(
            index.registerFile(100, "texture.blp"));

        const auto result =
            index.registerFile(200, "texture.blp");

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidData);

        EXPECT_TRUE(index.contains(100));
        EXPECT_FALSE(index.contains(200));
        EXPECT_EQ(index.size(), 1u);
    }

    TEST(AssetResourceIndexTests, DetectsNormalizedPathConflict)
    {
        AssetResourceIndex index;

        ASSERT_TRUE(
            index.registerFile(
                100,
                "textures/texture.blp"));

        const auto result =
            index.registerFile(
                200,
                "models/../textures/texture.blp");

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidData);

        EXPECT_EQ(index.size(), 1u);
    }

    TEST(AssetResourceIndexTests, ConflictPreservesOriginalPath)
    {
        AssetResourceIndex index;

        ASSERT_TRUE(
            index.registerFile(100, "first.blp"));

        ASSERT_FALSE(
            index.registerFile(100, "second.blp"));

        const auto result = index.find(100);

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value(),
            normalized("first.blp"));
    }

    TEST(AssetResourceIndexTests, FailedRegistrationDoesNotReservePath)
    {
        AssetResourceIndex index;

        ASSERT_TRUE(
            index.registerFile(100, "first.blp"));

        ASSERT_FALSE(
            index.registerFile(100, "second.blp"));

        ASSERT_TRUE(
            index.registerFile(200, "second.blp"));

        EXPECT_EQ(index.size(), 2u);
    }

    TEST(AssetResourceIndexTests, FailedRegistrationDoesNotReserveId)
    {
        AssetResourceIndex index;

        ASSERT_TRUE(
            index.registerFile(100, "first.blp"));

        ASSERT_FALSE(
            index.registerFile(200, "first.blp"));

        ASSERT_TRUE(
            index.registerFile(200, "second.blp"));

        EXPECT_EQ(index.size(), 2u);
    }

    TEST(AssetResourceIndexTests, AllowsSameBasenameInDifferentDirectories)
    {
        AssetResourceIndex index;

        ASSERT_TRUE(
            index.registerFile(
                100,
                "world/zone_a/tree.blp"));

        ASSERT_TRUE(
            index.registerFile(
                200,
                "world/zone_b/tree.blp"));

        EXPECT_EQ(index.size(), 2u);
    }

    TEST(AssetResourceIndexTests, ResolvesExistingFile)
    {
        TemporaryDirectory directory;

        ASSERT_FALSE(directory.path().empty());

        const auto path =
            directory.path() / "texture.blp";

        ASSERT_TRUE(createFile(path));

        AssetResourceIndex index;

        ASSERT_TRUE(index.registerFile(100, path));

        const auto result = index.resolve(100);

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value(),
            normalized(path));
    }

    TEST(AssetResourceIndexTests, RegistersMissingFile)
    {
        TemporaryDirectory directory;

        ASSERT_FALSE(directory.path().empty());

        const auto path =
            directory.path() / "missing.blp";

        AssetResourceIndex index;

        ASSERT_TRUE(index.registerFile(100, path));

        EXPECT_TRUE(index.contains(100));
        EXPECT_TRUE(index.find(100));
    }

    TEST(AssetResourceIndexTests, ResolveRejectsMissingFile)
    {
        TemporaryDirectory directory;

        ASSERT_FALSE(directory.path().empty());

        AssetResourceIndex index;

        ASSERT_TRUE(
            index.registerFile(
                100,
                directory.path() / "missing.blp"));

        const auto result = index.resolve(100);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::FileNotFound);

        EXPECT_TRUE(index.contains(100));
    }

    TEST(AssetResourceIndexTests, ResolveRejectsUnknownId)
    {
        const AssetResourceIndex index;

        const auto result = index.resolve(100);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::FileNotFound);
    }

    TEST(AssetResourceIndexTests, ResolveRejectsZeroId)
    {
        const AssetResourceIndex index;

        const auto result = index.resolve(0);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidArgument);
    }

    TEST(AssetResourceIndexTests, ResolveRejectsDirectory)
    {
        TemporaryDirectory directory;

        ASSERT_FALSE(directory.path().empty());

        AssetResourceIndex index;

        ASSERT_TRUE(
            index.registerFile(
                100,
                directory.path()));

        const auto result = index.resolve(100);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidData);
    }

    TEST(AssetResourceIndexTests, ResolvesFileCreatedAfterRegistration)
    {
        TemporaryDirectory directory;

        ASSERT_FALSE(directory.path().empty());

        const auto path =
            directory.path() / "texture.blp";

        AssetResourceIndex index;

        ASSERT_TRUE(index.registerFile(100, path));

        EXPECT_FALSE(index.resolve(100));

        ASSERT_TRUE(createFile(path));

        EXPECT_TRUE(index.resolve(100));
    }

    TEST(AssetResourceIndexTests, DetectsFileDeletedAfterRegistration)
    {
        TemporaryDirectory directory;

        ASSERT_FALSE(directory.path().empty());

        const auto path =
            directory.path() / "texture.blp";

        ASSERT_TRUE(createFile(path));

        AssetResourceIndex index;

        ASSERT_TRUE(index.registerFile(100, path));

        ASSERT_TRUE(index.resolve(100));

        ASSERT_TRUE(std::filesystem::remove(path));

        const auto result = index.resolve(100);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::FileNotFound);

        EXPECT_TRUE(index.contains(100));
        EXPECT_TRUE(index.find(100));
    }

    TEST(AssetResourceIndexTests, ResolvesEmptyRegularFile)
    {
        TemporaryDirectory directory;

        ASSERT_FALSE(directory.path().empty());

        const auto path =
            directory.path() / "empty.blp";

        {
            std::ofstream output(path);

            ASSERT_TRUE(output);
        }

        AssetResourceIndex index;

        ASSERT_TRUE(index.registerFile(100, path));

        EXPECT_TRUE(index.resolve(100));
    }

    TEST(AssetResourceIndexTests, ClearRemovesAllResources)
    {
        AssetResourceIndex index;

        ASSERT_TRUE(
            index.registerFile(100, "first.blp"));

        ASSERT_TRUE(
            index.registerFile(200, "second.blp"));

        index.clear();

        EXPECT_TRUE(index.empty());
        EXPECT_EQ(index.size(), 0u);

        EXPECT_FALSE(index.contains(100));
        EXPECT_FALSE(index.contains(200));
    }

    TEST(AssetResourceIndexTests, ClearResetsReverseIndex)
    {
        AssetResourceIndex index;

        ASSERT_TRUE(
            index.registerFile(100, "texture.blp"));

        index.clear();

        ASSERT_TRUE(
            index.registerFile(200, "texture.blp"));

        EXPECT_FALSE(index.contains(100));
        EXPECT_TRUE(index.contains(200));
        EXPECT_EQ(index.size(), 1u);
    }

    TEST(AssetResourceIndexTests, ClearAllowsIdReuse)
    {
        AssetResourceIndex index;

        ASSERT_TRUE(
            index.registerFile(100, "first.blp"));

        index.clear();

        ASSERT_TRUE(
            index.registerFile(100, "second.blp"));

        const auto result = index.find(100);

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value(),
            normalized("second.blp"));
    }

    TEST(AssetResourceIndexTests, ClearEmptyIndexIsSafe)
    {
        AssetResourceIndex index;

        index.clear();
        index.clear();

        EXPECT_TRUE(index.empty());
    }

    TEST(AssetResourceIndexTests, ReturnedPathIsIndependent)
    {
        AssetResourceIndex index;

        ASSERT_TRUE(
            index.registerFile(100, "texture.blp"));

        auto result = index.find(100);

        ASSERT_TRUE(result);

        result.value() = "modified.blp";

        const auto secondResult = index.find(100);

        ASSERT_TRUE(secondResult);

        EXPECT_EQ(
            secondResult.value(),
            normalized("texture.blp"));
    }

    TEST(AssetResourceIndexTests, RegistersSharedManifestResources)
    {
        TemporaryDirectory directory;

        ASSERT_FALSE(directory.path().empty());

        const auto root = directory.path();

        const auto treeDirectory =
            root / "world" / "zone" / "trees";

        const auto trunkPath =
            root / "world" / "zone" /
            "plants" / "trunk.blp";

        const auto canopyPath =
            treeDirectory / "canopy.blp";

        const auto vinesPath =
            root / "environment" / "vines.blp";

        AssetResourceIndex index;

        ASSERT_TRUE(
            index.registerFile(
                190374,
                treeDirectory /
                "../plants/trunk.blp"));

        ASSERT_TRUE(
            index.registerFile(
                190416,
                canopyPath));

        ASSERT_TRUE(
            index.registerFile(
                191272,
                treeDirectory /
                "../../../environment/vines.blp"));

        // Another model references the same trunk.

        ASSERT_TRUE(
            index.registerFile(
                190374,
                trunkPath));

        EXPECT_EQ(index.size(), 3u);

        const auto trunk = index.find(190374);
        const auto canopy = index.find(190416);
        const auto vines = index.find(191272);

        ASSERT_TRUE(trunk);
        ASSERT_TRUE(canopy);
        ASSERT_TRUE(vines);

        EXPECT_EQ(
            trunk.value(),
            normalized(trunkPath));

        EXPECT_EQ(
            canopy.value(),
            normalized(canopyPath));

        EXPECT_EQ(
            vines.value(),
            normalized(vinesPath));
    }
}
namespace wow::resource_management {
TEST(AssetResourceIndexTests, BatchAliasAndDataset)
{
    AssetResourceIndex index("classic");
    const AssetResourceIndex::Registration entries[] = {{42, "a.blp", "world/a.blp"}};
    ASSERT_TRUE(index.registerBatch(entries));
    ASSERT_TRUE(index.registerBatch(entries));
    auto id = index.canonicalIdentity({"classic", {}, "world/a.blp"});
    ASSERT_TRUE(id); EXPECT_EQ(id.value().fileDataId, 42u);
    EXPECT_FALSE(index.canonicalIdentity({"other", 42, {}}));
    auto unknown = index.canonicalIdentity({"classic", {}, "unknown"});
    ASSERT_TRUE(unknown); EXPECT_EQ(unknown.value().filename, "unknown");
    auto numeric = index.canonicalIdentity({"classic", 43, "world/a.blp"});
    ASSERT_TRUE(numeric); EXPECT_EQ(numeric.value().fileDataId, 43u);
}
TEST(AssetResourceIndexTests, BatchRollbackPreservesBothIndexesAndAliases)
{
    AssetResourceIndex index;
    const AssetResourceIndex::Registration initial[] = {{1, "a.blp", "a"}};
    ASSERT_TRUE(index.registerBatch(initial));
    const AssetResourceIndex::Registration bad[] = {{2, "b.blp", "b"}, {3, "c.blp", "a"}};
    EXPECT_FALSE(index.registerBatch(bad)); EXPECT_EQ(index.size(), 1u);
    auto id = index.canonicalIdentity({"wow.export", {}, "b"});
    ASSERT_TRUE(id); EXPECT_FALSE(id.value().fileDataId);
    EXPECT_TRUE(index.registerFile(4, "b.blp"));
    EXPECT_TRUE(index.registerFile(5, "c.blp"));
}
}
