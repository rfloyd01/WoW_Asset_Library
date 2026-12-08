#include "wow/resources/WowExportManifestLoader.h"

#include <algorithm>
#include <cstdint>
#include <limits>
#include <optional>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

#include <nlohmann/json.hpp>

#include "wow/core/Error.h"
#include "wow/io/BinaryFile.h"

namespace wow::resources
{
    namespace
    {
        using Json = nlohmann::json;

        using Path = std::filesystem::path;

        using PathResult = core::Result<Path>;

        using ManifestResult =
            core::Result<WowExportManifest>;

        using ReferenceResult =
            core::Result<WowExportResourceReference>;

        using ResourceList =
            std::vector<WowExportResourceReference>;

        using ResourceListResult =
            core::Result<ResourceList>;

        PathResult normalizeAbsolutePath(
            const Path& path)
        {
            if (path.empty())
            {
                return PathResult::failure({
                    core::ErrorCode::InvalidArgument,
                    "Manifest or export root path is empty.",
                    std::nullopt
                    });
            }

            std::error_code error;

            auto result =
                std::filesystem::absolute(path, error);

            if (error)
            {
                return PathResult::failure({
                    core::ErrorCode::InvalidArgument,
                    "Failed to normalize path: " +
                        path.string(),
                    std::nullopt
                    });
            }

            result = result.lexically_normal();

            result.make_preferred();

            // Remove a trailing directory separator,
            // except when the path is a filesystem root.

            if (!result.has_filename() &&
                result != result.root_path())
            {
                result = result.parent_path();
            }

            return PathResult::success(
                std::move(result));
        }

        bool isWithinRoot(
            const Path& path,
            const Path& root)
        {
            auto pathIterator = path.begin();

            for (auto rootIterator = root.begin();
                rootIterator != root.end();
                ++rootIterator)
            {
                if (pathIterator == path.end() ||
                    *pathIterator != *rootIterator)
                {
                    return false;
                }

                ++pathIterator;
            }

            return true;
        }

        core::Result<std::uint32_t> readFileDataId(
            const Json& object)
        {
            using IdResult =
                core::Result<std::uint32_t>;

            const auto iterator =
                object.find("fileDataID");

            if (iterator == object.end() ||
                !iterator->is_number_integer())
            {
                return IdResult::failure({
                    core::ErrorCode::InvalidData,
                    "Missing or invalid fileDataID.",
                    std::nullopt
                    });
            }

            std::uint64_t value = 0;

            if (iterator->is_number_unsigned())
            {
                value =
                    iterator->get<std::uint64_t>();
            }
            else
            {
                const auto signedValue =
                    iterator->get<std::int64_t>();

                if (signedValue <= 0)
                {
                    return IdResult::failure({
                        core::ErrorCode::InvalidData,
                        "fileDataID must be positive.",
                        std::nullopt
                        });
                }

                value =
                    static_cast<std::uint64_t>(
                        signedValue);
            }

            if (value == 0 ||
                value >
                std::numeric_limits<
                std::uint32_t>::max())
            {
                return IdResult::failure({
                    core::ErrorCode::InvalidData,
                    "fileDataID is outside the supported range.",
                    std::nullopt
                    });
            }

            return IdResult::success(
                static_cast<std::uint32_t>(value));
        }

        PathResult resolveResourcePath(
            std::string relativePath,
            const Path& manifestDirectory,
            const Path& exportRoot)
        {
            if (relativePath.empty() ||
                relativePath.find('\0') !=
                std::string::npos)
            {
                return PathResult::failure({
                    core::ErrorCode::InvalidData,
                    "Invalid manifest resource path.",
                    std::nullopt
                    });
            }

            // Normalize Windows-style separators.

            std::replace(
                relativePath.begin(),
                relativePath.end(),
                '\\',
                '/');

            // Reject absolute paths, Windows drive
            // references and control characters.

            for (const unsigned char character :
            relativePath)
            {
                if (character < 32 ||
                    character == 127 ||
                    character == ':')
                {
                    return PathResult::failure({
                        core::ErrorCode::InvalidData,
                        "Invalid character in resource path.",
                        std::nullopt
                        });
                }
            }

            // JSON strings contain UTF-8.

            const std::u8string utf8Path(
                relativePath.begin(),
                relativePath.end());

            const Path path{ utf8Path };

            if (path.is_absolute() ||
                path.has_root_name() ||
                path.has_root_directory() ||
                !path.has_filename() ||
                path.filename() == "." ||
                path.filename() == "..")
            {
                return PathResult::failure({
                    core::ErrorCode::InvalidData,
                    "Resource path must be relative "
                    "and identify a file.",
                    std::nullopt
                    });
            }

            auto physicalPath =
                (manifestDirectory / path)
                .lexically_normal();

            physicalPath.make_preferred();

            if (!isWithinRoot(
                physicalPath,
                exportRoot) ||
                physicalPath == exportRoot)
            {
                return PathResult::failure({
                    core::ErrorCode::InvalidData,
                    "Manifest resource path escapes "
                    "the export root: " +
                        relativePath,
                    std::nullopt
                    });
            }

            return PathResult::success(
                std::move(physicalPath));
        }

        ReferenceResult parseResource(
            const Json& object,
            const Path& manifestDirectory,
            const Path& exportRoot)
        {
            if (!object.is_object())
            {
                return ReferenceResult::failure({
                    core::ErrorCode::InvalidData,
                    "Manifest resource must be an object.",
                    std::nullopt
                    });
            }

            const auto id = readFileDataId(object);

            if (!id)
            {
                return ReferenceResult::failure(
                    id.error());
            }

            const auto file = object.find("file");

            if (file == object.end() ||
                !file->is_string())
            {
                return ReferenceResult::failure({
                    core::ErrorCode::InvalidData,
                    "Missing or invalid resource file path.",
                    std::nullopt
                    });
            }

            auto relativePath =
                file->get<std::string>();

            auto physicalPath =
                resolveResourcePath(
                    relativePath,
                    manifestDirectory,
                    exportRoot);

            if (!physicalPath)
            {
                return ReferenceResult::failure(
                    physicalPath.error());
            }

            return ReferenceResult::success({
                id.value(),
                std::move(relativePath),
                std::move(physicalPath.value())
                });
        }

        ResourceListResult parseResourceList(
            const Json& object,
            const std::string& name,
            const Path& manifestDirectory,
            const Path& exportRoot)
        {
            const auto iterator = object.find(name);

            if (iterator == object.end())
            {
                return ResourceListResult::failure({
                    core::ErrorCode::InvalidData,
                    "Missing manifest collection: " +
                        name,
                    std::nullopt
                    });
            }

            if (!iterator->is_array())
            {
                return ResourceListResult::failure({
                    core::ErrorCode::InvalidData,
                    "Manifest collection must be an array: " +
                        name,
                    std::nullopt
                    });
            }

            ResourceList resources;

            resources.reserve(iterator->size());

            for (std::size_t i = 0;
                i < iterator->size();
                ++i)
            {
                auto resource =
                    parseResource(
                        (*iterator)[i],
                        manifestDirectory,
                        exportRoot);

                if (!resource)
                {
                    auto error = resource.error();

                    error.message =
                        name +
                        "[" + std::to_string(i) + "]: " +
                        error.message;

                    return ResourceListResult::failure(
                        std::move(error));
                }

                resources.push_back(
                    std::move(resource.value()));
            }

            return ResourceListResult::success(
                std::move(resources));
        }
    }

    core::Result<WowExportManifest>
        WowExportManifestLoader::parse(
            std::string_view json,
            const std::filesystem::path& manifestPath,
            const std::filesystem::path& exportRoot)
    {
        auto normalizedManifest =
            normalizeAbsolutePath(manifestPath);

        if (!normalizedManifest)
        {
            return ManifestResult::failure(
                normalizedManifest.error());
        }

        auto normalizedRoot =
            normalizeAbsolutePath(exportRoot);

        if (!normalizedRoot)
        {
            return ManifestResult::failure(
                normalizedRoot.error());
        }

        const auto& manifestFile =
            normalizedManifest.value();

        const auto& root =
            normalizedRoot.value();

        if (!isWithinRoot(manifestFile, root) ||
            manifestFile == root)
        {
            return ManifestResult::failure({
                core::ErrorCode::InvalidArgument,
                "Manifest is outside the export root.",
                std::nullopt
                });
        }

        try
        {
            const auto document =
                Json::parse(
                    json.begin(),
                    json.end());

            if (!document.is_object())
            {
                return ManifestResult::failure({
                    core::ErrorCode::InvalidData,
                    "Manifest root must be a JSON object.",
                    std::nullopt
                    });
            }

            const auto id =
                readFileDataId(document);

            if (!id)
            {
                return ManifestResult::failure(
                    id.error());
            }

            const auto directory =
                manifestFile.parent_path();

            auto textures =
                parseResourceList(
                    document,
                    "textures",
                    directory,
                    root);

            if (!textures)
            {
                return ManifestResult::failure(
                    textures.error());
            }

            auto skins =
                parseResourceList(
                    document,
                    "skins",
                    directory,
                    root);

            if (!skins)
            {
                return ManifestResult::failure(
                    skins.error());
            }

            auto lodSkins =
                parseResourceList(
                    document,
                    "lodSkins",
                    directory,
                    root);

            if (!lodSkins)
            {
                return ManifestResult::failure(
                    lodSkins.error());
            }

            return ManifestResult::success({
                id.value(),
                std::move(normalizedManifest.value()),
                std::move(textures.value()),
                std::move(skins.value()),
                std::move(lodSkins.value())
                });
        }
        catch (const Json::parse_error& exception)
        {
            return ManifestResult::failure({
                core::ErrorCode::InvalidData,
                "Invalid manifest JSON: " +
                    std::string(exception.what()),
                exception.byte > 0
                    ? std::optional<std::size_t>{
                        exception.byte - 1 }
                    : std::nullopt
                });
        }
        catch (const Json::exception& exception)
        {
            return ManifestResult::failure({
                core::ErrorCode::InvalidData,
                "Failed to interpret manifest JSON: " +
                    std::string(exception.what()),
                std::nullopt
                });
        }
        catch (const std::filesystem::filesystem_error&
            exception)
        {
            return ManifestResult::failure({
                core::ErrorCode::InvalidData,
                "Invalid manifest filesystem path: " +
                    std::string(exception.what()),
                std::nullopt
                });
        }
    }

    core::Result<WowExportManifest>
        WowExportManifestLoader::load(
            const std::filesystem::path& manifestPath,
            const std::filesystem::path& exportRoot)
    {
        const auto file =
            io::BinaryFile::load(manifestPath);

        if (!file)
        {
            return ManifestResult::failure(
                file.error());
        }

        const auto bytes = file.value().data();

        if (bytes.empty())
        {
            return ManifestResult::failure({
                core::ErrorCode::InvalidData,
                "Manifest file is empty.",
                std::nullopt
                });
        }

        const std::string_view json{
            reinterpret_cast<const char*>(
                bytes.data()),
            bytes.size()
        };

        return parse(
            json,
            manifestPath,
            exportRoot);
    }

    core::Result<void>
        WowExportManifestLoader::registerResources(
            const WowExportManifest& manifest,
            AssetResourceIndex& index)
    {
        AssetResourceIndex candidate = index;

        const auto registerList =
            [&candidate](
                const ResourceList& resources,
                const std::string& name)
            -> core::Result<void>
            {
                for (std::size_t i = 0;
                    i < resources.size();
                    ++i)
                {
                    const auto& resource =
                        resources[i];

                    auto result =
                        candidate.registerFile(
                            resource.fileDataId,
                            resource.physicalPath);

                    if (!result)
                    {
                        auto error = result.error();

                        error.message =
                            name +
                            "[" +
                            std::to_string(i) +
                            "]: " +
                            error.message;

                        return core::Result<void>::failure(
                            std::move(error));
                    }
                }

                return core::Result<void>::success();
            };

        auto result =
            registerList(
                manifest.textures,
                "textures");

        if (!result)
        {
            return result;
        }

        result =
            registerList(
                manifest.skins,
                "skins");

        if (!result)
        {
            return result;
        }

        result =
            registerList(
                manifest.lodSkins,
                "lodSkins");

        if (!result)
        {
            return result;
        }

        index = std::move(candidate);

        return core::Result<void>::success();
    }
}