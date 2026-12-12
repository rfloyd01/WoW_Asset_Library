#pragma once
#include <ostream>
#include <string_view>
#include <cstdint>
#include "wow/core/Error.h"

namespace wow::tools
{
    enum class DiagnosticStyle { ByteOffset, Offset, DecimalOffset, BinaryOffset, CodeFirst, Blp };

    // Keep command-specific legacy labels and field ordering at the presentation boundary.
    inline void writeDiagnostic(std::ostream& out, const core::Error& error,
        DiagnosticStyle style)
    {
        const auto code = [&] { out << "Error code: " << static_cast<std::uint32_t>(error.code) << '\n'; };
        if (style == DiagnosticStyle::CodeFirst) code();
        out << (style == DiagnosticStyle::CodeFirst ? "Error message: " :
            style == DiagnosticStyle::Blp ? "BLP parsing failed: " : "Error: ") << error.message << '\n';
        const bool hex = style == DiagnosticStyle::ByteOffset || style == DiagnosticStyle::Offset;
        if (hex) code();
        if (!error.offset) return;
        const auto label = style == DiagnosticStyle::ByteOffset ? "Byte offset: " :
            style == DiagnosticStyle::BinaryOffset ? "Binary offset: " :
            (style == DiagnosticStyle::CodeFirst || style == DiagnosticStyle::Blp) ? "Error offset: " : "Offset: ";
        out << label << *error.offset;
        if (hex) out << " (0x" << std::hex << *error.offset << std::dec << ')';
        out << '\n';
    }
}
