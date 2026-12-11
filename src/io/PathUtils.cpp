#include "wow/io/PathUtils.h"

#include <utility>

namespace wow::io
{
    std::filesystem::path normalizeLexicalPath(
        std::filesystem::path path)
    {
        path = path.lexically_normal();
        path.make_preferred();

        return path;
    }

    std::filesystem::path normalizeAbsolutePath(
        const std::filesystem::path& path,
        std::error_code& error)
    {
        auto result =
            std::filesystem::absolute(path, error);

        if (error)
        {
            return result;
        }

        return normalizeLexicalPath(std::move(result));
    }

    std::filesystem::path removeTrailingSeparator(
        std::filesystem::path path)
    {
        if (!path.has_filename() &&
            path != path.root_path())
        {
            path = path.parent_path();
        }

        return path;
    }
}
