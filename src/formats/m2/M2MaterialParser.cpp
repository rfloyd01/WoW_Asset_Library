#include "wow/formats/m2/M2MaterialParser.h"

#include <utility>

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
                reader.position()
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
            const M2Array& descriptor)
    {
        const auto arrayResult =
            descriptor.resolve(
                modelData,
                M2MaterialRecordSize);

        if (!arrayResult)
        {
            return core::Result<
                std::vector<M2Material>>::failure(
                    arrayResult.error());
        }

        std::vector<M2Material> materials;

        if (descriptor.count > materials.max_size())
        {
            return core::Result<
                std::vector<M2Material>>::failure({
                    core::ErrorCode::InvalidData,
                    "M2 material count exceeds vector capacity.",
                    descriptor.offset
                    });
        }

        materials.reserve(descriptor.count);

        io::BinaryReader reader{
            arrayResult.value()
        };

        for (std::uint32_t i = 0;
            i < descriptor.count;
            ++i)
        {
            auto materialResult = read(reader);

            if (!materialResult)
            {
                auto error = materialResult.error();

                if (error.offset)
                {
                    *error.offset += descriptor.offset;
                }

                return core::Result<
                    std::vector<M2Material>>::failure(
                        std::move(error));
            }

            materials.push_back(
                std::move(materialResult).value());
        }

        return core::Result<
            std::vector<M2Material>>::success(
                std::move(materials));
    }
}