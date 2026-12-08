#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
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

    [[nodiscard]] inline Error withContext(Error error, std::string_view context)
    {
        error.message = std::string(context) + ": " + error.message;
        return error;
    }
}