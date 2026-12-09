#include "wow/formats/m2/M2LookupParser.h"

#include <utility>
#include "wow/io/ArrayParser.h"

#include "wow/core/Error.h"
#include "wow/io/BinaryReader.h"

namespace wow::formats::m2
{
    core::Result<std::vector<std::uint16_t>>
        M2LookupParser::parse(
            std::span<const std::byte> modelData,
            const io::ArrayDescriptor& descriptor)
    {
        return io::parseArray<std::uint16_t>(
            modelData, descriptor, M2LookupRecordSize,
            "M2 lookup count exceeds vector capacity.",
            [](io::BinaryReader& reader) { return reader.read<std::uint16_t>(); });
    }
}
