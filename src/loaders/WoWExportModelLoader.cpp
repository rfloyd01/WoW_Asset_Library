#include "wow/loaders/WowExportModelLoader.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>

#include "wow/core/Error.h"
#include "wow/io/BinaryFile.h"

#include "wow/formats/m2/M2Container.h"
#include "wow/formats/m2/M2ContainerParser.h"
#include "wow/formats/m2/M2Header.h"
#include "wow/formats/m2/M2HeaderParser.h"

#include "wow/loaders/M2ModelLoader.h"

#include "wow/resources/WowExportManifestLoader.h"
#include "wow/resources/WowExportResourceReference.h"

namespace wow::loaders
{
    namespace
    {
        using LoadResult =
            core::Result<WowExportLoadedModel>;

        using SkinIdResult =
            core::Result<std::uint32_t>;

        using ResourceReference =
            resources::WowExportResourceReference;

        core::Error withContext(
            core::Error error,
            std::string_view operation)
        {
            error.message =
                "Model loading [" +
                std::string(operation) +
                "]: " +
                error.message;

            return error;
        }

        bool containsResource(
            std::span<const ResourceReference> resources,
            std::uint32_t fileDataId)
        {
            return std::any_of(
                resources.begin(),
                resources.end(),
                [fileDataId](
                    const ResourceReference& resource)
                {
                    return resource.fileDataId ==
                        fileDataId;
                });
        }

        SkinIdResult selectPrimarySkin(
            const formats::m2::M2Container& container,
            const formats::m2::M2Header& header,
            const resources::WowExportManifest& manifest)
        {
            if (header.skinProfileCount == 0)
            {
                return SkinIdResult::failure({
                    core::ErrorCode::InvalidData,
                    "M2 contains no regular skin profiles.",
                    std::nullopt
                    });
            }

            const auto skinIds =
                container.skinFileIds();

            if (skinIds.empty())
            {
                return SkinIdResult::failure({
                    core::ErrorCode::UnsupportedFormat,
                    "M2 contains no SFID references.",
                    std::nullopt
                    });
            }

            if (skinIds.size() <
                header.skinProfileCount)
            {
                return SkinIdResult::failure({
                    core::ErrorCode::InvalidData,
                    "SFID count is smaller than the "
                    "regular skin profile count.",
                    std::nullopt
                    });
            }

            const auto primaryId =
                skinIds.front();

            if (primaryId == 0)
            {
                return SkinIdResult::failure({
                    core::ErrorCode::InvalidData,
                    "Primary SKIN FileDataID is zero.",
                    std::nullopt
                    });
            }

            if (!containsResource(
                manifest.skins,
                primaryId))
            {
                return SkinIdResult::failure({
                    core::ErrorCode::InvalidData,
                    "Primary SKIN FileDataID " +
                        std::to_string(primaryId) +
                        " is absent from manifest skins.",
                    std::nullopt
                    });
            }

            return SkinIdResult::success(primaryId);
        }

        core::Result<void> validateTextureDependencies(
            const formats::m2::M2Container& container,
            const resources::WowExportManifest& manifest)
        {
            const auto textureIds =
                container.textureFileIds();

            for (std::size_t i = 0;
                i < textureIds.size();
                ++i)
            {
                const auto fileDataId =
                    textureIds[i];

                // Zero is not a physical resource identity.
                // Preserve unresolved native texture slots.

                if (fileDataId == 0)
                {
                    continue;
                }

                if (!containsResource(
                    manifest.textures,
                    fileDataId))
                {
                    return core::Result<void>::failure({
                        core::ErrorCode::InvalidData,
                        "Native TXID[" +
                            std::to_string(i) +
                            "] FileDataID " +
                            std::to_string(fileDataId) +
                            " is absent from manifest textures.",
                        std::nullopt
                        });
                }
            }

            return core::Result<void>::success();
        }
    }

    core::Result<WowExportLoadedModel>
        WowExportModelLoader::load(
            const std::filesystem::path& m2Path,
            const std::filesystem::path& manifestPath,
            const std::filesystem::path& exportRoot)
    {
        if (m2Path.empty())
        {
            return LoadResult::failure({
                core::ErrorCode::InvalidArgument,
                "M2 path is empty.",
                std::nullopt
                });
        }

        auto manifest =
            resources::WowExportManifestLoader::load(
                manifestPath,
                exportRoot);

        if (!manifest)
        {
            return LoadResult::failure(
                withContext(
                    manifest.error(),
                    "manifest loading"));
        }

        resources::AssetResourceIndex resourceIndex;

        const auto registration =
            resources::WowExportManifestLoader::
            registerResources(
                manifest.value(),
                resourceIndex);

        if (!registration)
        {
            return LoadResult::failure(
                withContext(
                    registration.error(),
                    "resource registration"));
        }

        const auto m2File =
            io::BinaryFile::load(m2Path);

        if (!m2File)
        {
            return LoadResult::failure(
                withContext(
                    m2File.error(),
                    "M2 file loading"));
        }

        auto primarySkin =
            [&]() -> SkinIdResult
            {
                const auto container =
                    formats::m2::M2ContainerParser::parse(
                        m2File.value().data());

                if (!container)
                {
                    return SkinIdResult::failure(
                        withContext(
                            container.error(),
                            "M2 container parsing"));
                }

                const auto header =
                    formats::m2::M2HeaderParser::parse(
                        container.value().modelData());

                if (!header)
                {
                    return SkinIdResult::failure(
                        withContext(
                            header.error(),
                            "M2 header parsing"));
                }

                auto selected =
                    selectPrimarySkin(
                        container.value(),
                        header.value(),
                        manifest.value());

                if (!selected)
                {
                    return SkinIdResult::failure(
                        withContext(
                            selected.error(),
                            "primary SKIN selection"));
                }

                const auto textures =
                    validateTextureDependencies(
                        container.value(),
                        manifest.value());

                if (!textures)
                {
                    return SkinIdResult::failure(
                        withContext(
                            textures.error(),
                            "texture dependency validation"));
                }

                return selected;
            }();

        if (!primarySkin)
        {
            return LoadResult::failure(
                primarySkin.error());
        }

        auto skinPath =
            resourceIndex.resolve(
                primarySkin.value());

        if (!skinPath)
        {
            return LoadResult::failure(
                withContext(
                    skinPath.error(),
                    "primary SKIN resolution"));
        }

        const auto skinFile =
            io::BinaryFile::load(
                skinPath.value());

        if (!skinFile)
        {
            return LoadResult::failure(
                withContext(
                    skinFile.error(),
                    "SKIN file loading"));
        }

        auto resolvedModel =
            M2ModelLoader::load(
                m2File.value().data(),
                skinFile.value().data());

        if (!resolvedModel)
        {
            return LoadResult::failure(
                withContext(
                    resolvedModel.error(),
                    "model assembly"));
        }

        return LoadResult::success({
            std::move(resolvedModel.value()),
            std::move(manifest.value()),
            std::move(resourceIndex),
            m2File.value().path(),
            std::move(skinPath.value()),
            primarySkin.value()
            });
    }
}