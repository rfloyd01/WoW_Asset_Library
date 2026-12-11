#include "wow/formats/m2/M2TextureParser.h"

#include <algorithm>
#include <string>
#include <utility>
#include "wow/io/ArrayParser.h"

#include "wow/core/Error.h"

namespace wow::formats::m2
{
    namespace
    {
        core::Result<std::string> decodeFilename(
            std::span<const std::byte> modelData,
            const io::ArrayDescriptor& descriptor)
        {
            auto dataResult =
                descriptor.resolve(modelData, 1);

            if (!dataResult)
            {
                return core::Result<std::string>::failure(
                    std::move(dataResult).error());
            }

            const auto data = dataResult.value();

            if (data.empty())
            {
                return core::Result<std::string>::success(
                    std::string{});
            }

            if (data.back() != std::byte{ 0 })
            {
                return core::Result<std::string>::failure({
                    core::ErrorCode::InvalidData,
                    "M2 texture filename is not null-terminated.",
                    static_cast<std::size_t>(descriptor.offset)
                        + data.size() - 1
                    });
            }

            const auto terminator =
                std::find(
                    data.begin(),
                    data.end() - 1,
                    std::byte{ 0 });

            if (terminator != data.end() - 1)
            {
                return core::Result<std::string>::failure({
                    core::ErrorCode::InvalidData,
                    "M2 texture filename contains an embedded null.",
                    static_cast<std::size_t>(descriptor.offset)
                        + static_cast<std::size_t>(
                            terminator - data.begin())
                    });
            }

            return core::Result<std::string>::success(
                std::string{
                    reinterpret_cast<const char*>(data.data()),
                    data.size() - 1
                });
        }
    }

    core::Result<M2Texture>
        M2TextureParser::read(
            io::BinaryReader& reader,
            std::span<const std::byte> modelData)
    {
        if (reader.remaining() < M2TextureRecordSize)
        {
            return core::Result<M2Texture>::failure({
                core::ErrorCode::OutOfBounds,
                "Incomplete M2 texture record.",
                reader.absolutePosition()
                });
        }

        auto recordReader = reader;

        M2Texture texture;

        texture.type =
            recordReader.read<std::uint32_t>().value();

        texture.flags =
            recordReader.read<std::uint32_t>().value();

        auto descriptorResult =
            io::ArrayDescriptor::read(recordReader);

        if (!descriptorResult)
        {
            return core::Result<M2Texture>::failure(std::move(descriptorResult).error());
        }

        texture.filenameDescriptor =
            descriptorResult.value();

        auto filenameResult =
            decodeFilename(
                modelData,
                texture.filenameDescriptor);

        if (!filenameResult)
        {
            return core::Result<M2Texture>::failure(std::move(filenameResult).error());
        }

        texture.filename = std::move(filenameResult).value();

        reader = recordReader;

        return core::Result<M2Texture>::success(std::move(texture));
    }

    core::Result<std::vector<M2Texture>>
        M2TextureParser::parse(
            std::span<const std::byte> modelData,
            const io::ArrayDescriptor& descriptor)
    {
        return io::parseArray<M2Texture>(
            modelData, descriptor, M2TextureRecordSize,
            "M2 texture count exceeds vector capacity.",
            [modelData](io::BinaryReader& reader) { return read(reader, modelData); });
    }
}
