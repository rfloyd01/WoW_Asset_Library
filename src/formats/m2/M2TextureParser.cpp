#include "wow/formats/m2/M2TextureParser.h"

#include <algorithm>
#include <string>
#include <utility>

#include "wow/core/Error.h"

namespace wow::formats::m2
{
    namespace
    {
        core::Result<std::string> decodeFilename(
            std::span<const std::byte> modelData,
            const M2Array& descriptor)
        {
            const auto dataResult =
                descriptor.resolve(modelData, 1);

            if (!dataResult)
            {
                return core::Result<std::string>::failure(
                    dataResult.error());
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
                reader.position()
                });
        }

        auto recordReader = reader;

        M2Texture texture;

        texture.type =
            recordReader.read<std::uint32_t>().value();

        texture.flags =
            recordReader.read<std::uint32_t>().value();

        auto descriptorResult =
            M2Array::read(recordReader);

        if (!descriptorResult)
        {
            return core::Result<M2Texture>::failure(
                descriptorResult.error());
        }

        texture.filenameDescriptor =
            descriptorResult.value();

        auto filenameResult =
            decodeFilename(
                modelData,
                texture.filenameDescriptor);

        if (!filenameResult)
        {
            return core::Result<M2Texture>::failure(
                filenameResult.error());
        }

        texture.filename =
            std::move(filenameResult).value();

        reader = recordReader;

        return core::Result<M2Texture>::success(
            std::move(texture));
    }

    core::Result<std::vector<M2Texture>>
        M2TextureParser::parse(
            std::span<const std::byte> modelData,
            const M2Array& descriptor)
    {
        const auto arrayResult =
            descriptor.resolve(
                modelData,
                M2TextureRecordSize);

        if (!arrayResult)
        {
            return core::Result<
                std::vector<M2Texture>>::failure(
                    arrayResult.error());
        }

        std::vector<M2Texture> textures;

        if (descriptor.count > textures.max_size())
        {
            return core::Result<
                std::vector<M2Texture>>::failure({
                    core::ErrorCode::InvalidData,
                    "M2 texture count exceeds vector capacity.",
                    descriptor.offset
                    });
        }

        textures.reserve(descriptor.count);

        io::BinaryReader reader{ modelData };

        if (!descriptor.empty())
        {
            const auto seekResult =
                reader.seek(descriptor.offset);

            if (!seekResult)
            {
                return core::Result<
                    std::vector<M2Texture>>::failure(
                        seekResult.error());
            }
        }

        for (std::uint32_t i = 0;
            i < descriptor.count;
            ++i)
        {
            auto textureResult =
                read(reader, modelData);

            if (!textureResult)
            {
                return core::Result<
                    std::vector<M2Texture>>::failure(
                        textureResult.error());
            }

            textures.push_back(
                std::move(textureResult).value());
        }

        return core::Result<
            std::vector<M2Texture>>::success(
                std::move(textures));
    }
}