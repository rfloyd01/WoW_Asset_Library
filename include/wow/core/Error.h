#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <limits>
#include <string>
#include <string_view>

namespace wow::core
{
    enum class ErrorCode : std::uint32_t
    {
        // General
        Unknown,
        InvalidArgument,

        // File I/O
        FileNotFound,
        FileOpenFailed,
        FileReadFailed,
        FileWriteFailed,

        // Binary I/O
        OutOfBounds,

        // Format Parsing
        InvalidMagic,
        UnsupportedVersion,
        UnsupportedFormat,
        InvalidData
    };

    struct Error
    {
        ErrorCode code = ErrorCode::Unknown;
        std::string message;
        std::optional<std::size_t> offset;
    };

    // Translate a relative offset without wrapping. Unknown origins stay unknown.
    [[nodiscard]] inline constexpr std::optional<std::size_t> absoluteOffset(
        std::optional<std::size_t> base, std::size_t relative) noexcept
    {
        if (!base || relative > (std::numeric_limits<std::size_t>::max)() - *base)
            return std::nullopt;
        return *base + relative;
    }

    [[nodiscard]] inline Error rebaseError(Error error, std::size_t base) noexcept
    {
        if (error.offset)
            error.offset = absoluteOffset(base, *error.offset);
        return error;
    }

    [[nodiscard]] inline Error withContext(Error error, std::string_view context)
    {
        error.message = std::string(context) + ": " + error.message;
        return error;
    }
}