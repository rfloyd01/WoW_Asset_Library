#include "wow/formats/m2/M2MaterialParser.h"

#include <utility>
#include "wow/io/ArrayParser.h"

#include "wow/core/Error.h"

namespace wow::formats::m2
{
    core::Result<M2Material>
        M2MaterialParser::read(
            io::BinaryReader& reader)
    {
        if (reader.remaining() < M2MaterialRecordSize)
        {
            return core::Result<M2Material>::failure({
                core::ErrorCode::OutOfBounds,
                "Incomplete M2 material record.",
                reader.absolutePosition()
                });
        }

        M2Material material;

        material.flags =
            reader.read<std::uint16_t>().value();

        material.blendingMode =
            reader.read<std::uint16_t>().value();

        return core::Result<M2Material>::success(
            material);
    }

    core::Result<std::vector<M2Material>>
        M2MaterialParser::parse(
            std::span<const std::byte> modelData,
            const io::ArrayDescriptor& descriptor)
    {
        return io::parseArray<M2Material>(
            modelData, descriptor, M2MaterialRecordSize,
            "M2 material count exceeds vector capacity.",
            [](io::BinaryReader& reader) { return read(reader); });
    }
}
