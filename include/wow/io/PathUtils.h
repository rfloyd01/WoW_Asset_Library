#pragma once

#include <filesystem>
#include <system_error>

namespace wow::io
{
    [[nodiscard]]
    std::filesystem::path normalizeLexicalPath(
        std::filesystem::path path);

    [[nodiscard]]
    std::filesystem::path normalizeAbsolutePath(
        const std::filesystem::path& path,
        std::error_code& error);

    // Removes a trailing separator without removing a filesystem root.
    [[nodiscard]]
    std::filesystem::path removeTrailingSeparator(
        std::filesystem::path path);
}
