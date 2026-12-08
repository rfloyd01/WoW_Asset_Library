#include "wow/resources/AssetResourceIndex.h"

#include <optional>
#include <string>
#include <system_error>
#include <utility>

#include "wow/core/Error.h"

namespace wow::resources
{
    namespace
    {
        core::Result<std::filesystem::path>
            normalizePath(
                const std::filesystem::path& path)
        {
            using PathResult =
                core::Result<std::filesystem::path>;

            if (path.empty())
            {
                return PathResult::failure({
                    core::ErrorCode::InvalidArgument,
                    "Asset resource path is empty.",
                    std::nullopt
                    });
            }

            std::error_code error;

            auto absolutePath =
                std::filesystem::absolute(
                    path,
                    error);

            if (error)
            {
                return PathResult::failure({
                    core::ErrorCode::InvalidArgument,
                    "Failed to normalize asset resource path: " +
                        path.string() +
                        " (" + error.message() + ")",
                    std::nullopt
                    });
            }

            absolutePath =
                absolutePath.lexically_normal();

            absolutePath.make_preferred();

            return PathResult::success(
                std::move(absolutePath));
        }
    }

    core::Result<void>
        AssetResourceIndex::registerFile(
            std::uint32_t fileDataId,
            const std::filesystem::path& path)
    {
        if (fileDataId == 0)
        {
            return core::Result<void>::failure({
                core::ErrorCode::InvalidArgument,
                "Asset FileDataID cannot be zero.",
                std::nullopt
                });
        }

        auto normalization =
            normalizePath(path);

        if (!normalization)
        {
            return core::Result<void>::failure(
                normalization.error());
        }

        const auto& normalizedPath =
            normalization.value();

        // Check the forward index.

        const auto existingFile =
            m_files.find(fileDataId);

        if (existingFile != m_files.end())
        {
            if (existingFile->second ==
                normalizedPath)
            {
                return core::Result<void>::success();
            }

            return core::Result<void>::failure({
                core::ErrorCode::InvalidData,
                "Conflicting paths for FileDataID " +
                    std::to_string(fileDataId) +
                    ": " +
                    existingFile->second.string() +
                    " and " +
                    normalizedPath.string(),
                std::nullopt
                });
        }

        // Check the reverse index.

        const auto existingId =
            m_fileIds.find(normalizedPath);

        if (existingId != m_fileIds.end())
        {
            return core::Result<void>::failure({
                core::ErrorCode::InvalidData,
                "Asset resource path is already registered "
                "to FileDataID " +
                    std::to_string(existingId->second) +
                    ": " +
                    normalizedPath.string(),
                std::nullopt
                });
        }

        // Insert into both indexes.

        const auto [iterator, inserted] =
            m_files.emplace(
                fileDataId,
                normalizedPath);

        try
        {
            const auto reverseInsertion =
                m_fileIds.emplace(
                    normalizedPath,
                    fileDataId);

            if (!reverseInsertion.second)
            {
                m_files.erase(iterator);

                return core::Result<void>::failure({
                    core::ErrorCode::InvalidData,
                    "Failed to register reverse asset identity.",
                    std::nullopt
                    });
            }
        }
        catch (...)
        {
            m_files.erase(iterator);

            throw;
        }

        return core::Result<void>::success();
    }

    core::Result<std::filesystem::path>
        AssetResourceIndex::find(
            std::uint32_t fileDataId) const
    {
        using PathResult =
            core::Result<std::filesystem::path>;

        if (fileDataId == 0)
        {
            return PathResult::failure({
                core::ErrorCode::InvalidArgument,
                "Asset FileDataID cannot be zero.",
                std::nullopt
                });
        }

        const auto iterator =
            m_files.find(fileDataId);

        if (iterator == m_files.end())
        {
            return PathResult::failure({
                core::ErrorCode::FileNotFound,
                "Unregistered asset FileDataID: " +
                    std::to_string(fileDataId),
                std::nullopt
                });
        }

        return PathResult::success(
            iterator->second);
    }

    core::Result<std::filesystem::path>
        AssetResourceIndex::resolve(
            std::uint32_t fileDataId) const
    {
        using PathResult =
            core::Result<std::filesystem::path>;

        auto lookup = find(fileDataId);

        if (!lookup)
        {
            return lookup;
        }

        const auto& path = lookup.value();

        std::error_code error;

        const auto status =
            std::filesystem::status(
                path,
                error);

        if (status.type() ==
            std::filesystem::file_type::not_found ||
            error ==
            std::errc::no_such_file_or_directory)
        {
            return PathResult::failure({
                core::ErrorCode::FileNotFound,
                "Asset resource does not exist for FileDataID " +
                    std::to_string(fileDataId) +
                    ": " +
                    path.string(),
                std::nullopt
                });
        }

        if (error)
        {
            return PathResult::failure({
                core::ErrorCode::FileOpenFailed,
                "Failed to inspect asset resource: " +
                    path.string() +
                    " (" + error.message() + ")",
                std::nullopt
                });
        }

        if (!std::filesystem::is_regular_file(status))
        {
            return PathResult::failure({
                core::ErrorCode::InvalidData,
                "Asset resource is not a regular file: " +
                    path.string(),
                std::nullopt
                });
        }

        return lookup;
    }

    bool AssetResourceIndex::contains(
        std::uint32_t fileDataId) const noexcept
    {
        return m_files.contains(fileDataId);
    }

    std::size_t AssetResourceIndex::size()
        const noexcept
    {
        return m_files.size();
    }

    bool AssetResourceIndex::empty()
        const noexcept
    {
        return m_files.empty();
    }

    void AssetResourceIndex::clear() noexcept
    {
        m_files.clear();
        m_fileIds.clear();
    }
}