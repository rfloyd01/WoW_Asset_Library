#pragma once

#include <cstddef>
#include <string_view>

namespace wow::formats::obj
{
    // OBJ/MTL tokens are intentionally restricted to portable ASCII.
    [[nodiscard]] constexpr bool isTokenCharacter(char c) noexcept
    {
        return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
            (c >= '0' && c <= '9') || c == '_' || c == '-' || c == '.';
    }

    [[nodiscard]] constexpr bool isSafeToken(std::string_view token) noexcept
    {
        if (token.empty()) return false;
        for (char c : token)
            if (!isTokenCharacter(c)) return false;
        return true;
    }

    [[nodiscard]] constexpr bool isReservedFilename(std::string_view name) noexcept
    {
        name = name.substr(0, name.find('.'));
        const auto equal = [](std::string_view a, std::string_view b) {
            if (a.size() != b.size()) return false;
            for (std::size_t i = 0; i < a.size(); ++i)
            {
                char c = a[i];
                if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A');
                if (c != b[i]) return false;
            }
            return true;
        };
        return equal(name, "CON") || equal(name, "PRN") ||
            equal(name, "AUX") || equal(name, "NUL") ||
            (name.size() == 4 && name[3] >= '0' && name[3] <= '9' &&
             (equal(name.substr(0, 3), "COM") || equal(name.substr(0, 3), "LPT")));
    }

    [[nodiscard]] constexpr bool isSafeFilename(std::string_view name) noexcept
    {
        return isSafeToken(name) && name != "." && name != ".." &&
            name.front() != '-' && name.back() != '.' && !isReservedFilename(name);
    }

    [[nodiscard]] constexpr bool isSafePackageStem(std::string_view stem) noexcept
    {
        return isSafeFilename(stem) && stem.find('.') == std::string_view::npos;
    }

    // A portable relative path, not an OS path or an MTL option.
    [[nodiscard]] constexpr bool isSafeRelativePath(std::string_view path) noexcept
    {
        while (!path.empty())
        {
            const auto separator = path.find('/');
            if (!isSafeFilename(path.substr(0, separator))) return false;
            if (separator == std::string_view::npos) return true;
            path.remove_prefix(separator + 1);
        }
        return false;
    }
}
