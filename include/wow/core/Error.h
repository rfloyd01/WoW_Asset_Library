#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>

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
}