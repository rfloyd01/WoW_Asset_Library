#include "wow/formats/m2/M2LookupParser.h"

#include <utility>

#include "wow/core/Error.h"
#include "wow/io/BinaryReader.h"

namespace wow::formats::m2
{
    core::Result<std::vector<std::uint16_t>>
        M2LookupParser::parse(
            std::span<const std::byte> modelData,
            const M2Array& descriptor)
    {
        const auto arrayResult =
            descriptor.resolve(
                modelData,
                M2LookupRecordSize);

        if (!arrayResult)
        {
            return core::Result<
                std::vector<std::uint16_t>>::failure(
                    arrayResult.error());
        }

        std::vector<std::uint16_t> entries;

        if (descriptor.count > entries.max_size())
        {
            return core::Result<
                std::vector<std::uint16_t>>::failure({
                    core::ErrorCode::InvalidData,
                    "M2 lookup count exceeds vector capacity.",
                    descriptor.offset
                    });
        }

        entries.reserve(descriptor.count);

        io::BinaryReader reader{
            arrayResult.value()
        };

        for (std::uint32_t i = 0;
            i < descriptor.count;
            ++i)
        {
            auto entryResult =
                reader.read<std::uint16_t>();

            if (!entryResult)
            {
                auto error = entryResult.error();

                if (error.offset)
                {
                    *error.offset += descriptor.offset;
                }

                return core::Result<
                    std::vector<std::uint16_t>>::failure(
                        std::move(error));
            }

            entries.push_back(entryResult.value());
        }

        return core::Result<
            std::vector<std::uint16_t>>::success(
                std::move(entries));
    }
}