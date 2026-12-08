#include "wow/formats/skin/SkinTopologyParser.h"

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "wow/core/Error.h"
#include "wow/io/BinaryReader.h"

namespace wow::formats::skin
{
    namespace
    {
        core::Result<std::vector<std::uint16_t>>
            readUint16Array(
                std::span<const std::byte> data,
                const m2::M2Array& descriptor,
                const char* name)
        {
            using Array = std::vector<std::uint16_t>;

            if (!descriptor.empty() &&
                descriptor.offset < SkinHeaderSize)
            {
                return core::Result<Array>::failure({
                    core::ErrorCode::InvalidData,
                    std::string{"SKIN array overlaps header: "} +
                        name + ".",
                    descriptor.offset
                    });
            }

            const auto bytesResult =
                descriptor.resolve(
                    data,
                    sizeof(std::uint16_t));

            if (!bytesResult)
            {
                auto error = bytesResult.error();

                error.message =
                    std::string{ "Invalid SKIN array " } +
                    name + ": " + error.message;

                return core::Result<Array>::failure(
                    std::move(error));
            }

            Array values;

            if (descriptor.count > values.max_size())
            {
                return core::Result<Array>::failure({
                    core::ErrorCode::InvalidData,
                    std::string{"SKIN array exceeds capacity: "} +
                        name + ".",
                    descriptor.offset
                    });
            }

            values.reserve(descriptor.count);

            io::BinaryReader reader{
                bytesResult.value()
            };

            for (std::uint32_t i = 0;
                i < descriptor.count;
                ++i)
            {
                auto valueResult =
                    reader.read<std::uint16_t>();

                if (!valueResult)
                {
                    auto error = valueResult.error();

                    if (error.offset)
                    {
                        *error.offset += descriptor.offset;
                    }

                    return core::Result<Array>::failure(
                        std::move(error));
                }

                values.push_back(valueResult.value());
            }

            return core::Result<Array>::success(
                std::move(values));
        }
    }

    core::Result<SkinTopology>
        SkinTopologyParser::parse(
            std::span<const std::byte> data,
            const SkinHeader& header)
    {
        if (header.triangleIndices.count % 3 != 0)
        {
            return core::Result<SkinTopology>::failure({
                core::ErrorCode::InvalidData,
                "SKIN triangle index count is not "
                "divisible by three.",
                12
                });
        }

        auto lookupResult = readUint16Array(
            data,
            header.vertexLookup,
            "vertex lookup");

        if (!lookupResult)
        {
            return core::Result<SkinTopology>::failure(
                lookupResult.error());
        }

        auto indicesResult = readUint16Array(
            data,
            header.triangleIndices,
            "triangle indices");

        if (!indicesResult)
        {
            return core::Result<SkinTopology>::failure(
                indicesResult.error());
        }

        auto lookup = std::move(lookupResult).value();

        auto indices = std::move(indicesResult).value();

        for (std::size_t i = 0;
            i < indices.size();
            ++i)
        {
            const auto index = indices[i];

            if (index >= lookup.size())
            {
                const auto offset =
                    static_cast<std::size_t>(
                        header.triangleIndices.offset) +
                    i * SkinTriangleIndexRecordSize;

                return core::Result<SkinTopology>::failure({
                    core::ErrorCode::InvalidData,
                    "SKIN triangle index " +
                        std::to_string(i) +
                        " references vertex lookup entry " +
                        std::to_string(index) +
                        ", but the lookup contains only " +
                        std::to_string(lookup.size()) +
                        " entries.",
                    offset
                    });
            }
        }

        SkinTopology topology;

        topology.m_vertexLookup = std::move(lookup);

        topology.m_triangleIndices = std::move(indices);

        return core::Result<SkinTopology>::success(
            std::move(topology));
    }
}