#include "wow/formats/skin/SkinTextureUnitParser.h"

#include <utility>

#include "wow/core/Error.h"
#include "wow/formats/skin/SkinHeader.h"

namespace wow::formats::skin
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
                reader.position()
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
            const m2::M2Array& descriptor)
    {
        const auto arrayResult =
            descriptor.resolve(
                data,
                SkinTextureUnitRecordSize);

        if (!arrayResult)
        {
            return core::Result<
                std::vector<SkinTextureUnit>>::failure(
                    arrayResult.error());
        }

        std::vector<SkinTextureUnit> units;

        if (descriptor.count > units.max_size())
        {
            return core::Result<
                std::vector<SkinTextureUnit>>::failure({
                    core::ErrorCode::InvalidData,
                    "SKIN texture unit count exceeds vector capacity.",
                    descriptor.offset
                    });
        }

        units.reserve(descriptor.count);

        io::BinaryReader reader{
            arrayResult.value()
        };

        for (std::uint32_t i = 0;
            i < descriptor.count;
            ++i)
        {
            auto unitResult = read(reader);

            if (!unitResult)
            {
                auto error = unitResult.error();

                if (error.offset)
                {
                    *error.offset += descriptor.offset;
                }

                return core::Result<
                    std::vector<SkinTextureUnit>>::failure(
                        std::move(error));
            }

            units.push_back(
                std::move(unitResult).value());
        }

        return core::Result<
            std::vector<SkinTextureUnit>>::success(
                std::move(units));
    }
}