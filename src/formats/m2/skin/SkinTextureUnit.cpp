#include "wow/formats/m2/skin/SkinTextureUnit.h"

#include <utility>
#include "wow/io/ArrayParser.h"

#include "wow/core/Error.h"
#include "wow/formats/m2/skin/SkinHeader.h"

namespace wow::formats::m2::skin
{
    core::Result<SkinTextureUnit>
        SkinTextureUnitParser::read(
            io::BinaryReader& reader)
    {
        if (reader.remaining() < SkinTextureUnitRecordSize)
        {
            return core::Result<SkinTextureUnit>::failure({
                core::ErrorCode::OutOfBounds,
                "Incomplete SKIN texture unit record.",
                reader.absolutePosition()
                });
        }

        SkinTextureUnit unit;

        unit.flags =
            reader.read<std::uint8_t>().value();

        unit.priority =
            reader.read<std::int8_t>().value();

        unit.shaderId =
            reader.read<std::uint16_t>().value();

        unit.skinSectionIndex =
            reader.read<std::uint16_t>().value();

        unit.flags2 =
            reader.read<std::uint16_t>().value();

        unit.colorIndex =
            reader.read<std::uint16_t>().value();

        unit.materialIndex =
            reader.read<std::uint16_t>().value();

        unit.materialLayer =
            reader.read<std::uint16_t>().value();

        unit.textureCount =
            reader.read<std::uint16_t>().value();

        unit.textureComboIndex =
            reader.read<std::uint16_t>().value();

        unit.textureCoordComboIndex =
            reader.read<std::uint16_t>().value();

        unit.textureWeightComboIndex =
            reader.read<std::uint16_t>().value();

        unit.textureTransformComboIndex =
            reader.read<std::uint16_t>().value();

        return core::Result<SkinTextureUnit>::success(
            unit);
    }

    core::Result<std::vector<SkinTextureUnit>>
        SkinTextureUnitParser::parse(
            std::span<const std::byte> data,
            const io::ArrayDescriptor& descriptor)
    {
        return io::parseArray<SkinTextureUnit>(
            data, descriptor, SkinTextureUnitRecordSize,
            "SKIN texture unit count exceeds vector capacity.",
            [](io::BinaryReader& reader) { return read(reader); });
    }
}
