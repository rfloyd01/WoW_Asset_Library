#include <wow/formats/blp/BlpParser.h>
#include <wow/io/BinaryReader.h>
#include <wow/formats/codecs/BcLayout.h>

#include <algorithm>
#include <bit>
#include <cstring>
#include <limits>
#include <utility>
#include <vector>

namespace wow::formats::blp
{
    using core::Error;
    using core::ErrorCode;
    using core::Result;
    using io::BinaryReader;

    namespace
    {
        using assets::TextureFormat;

        Result<std::uint32_t> expectedMipmapSize(
            TextureFormat format,
            std::uint32_t width,
            std::uint32_t height,
            std::uint8_t alphaDepth
        )
        {
            constexpr std::uint64_t maxSize =
                std::numeric_limits<std::uint32_t>::max();

            const std::uint64_t w = width;
            const std::uint64_t h = height;

            const auto overflowError = []()
                {
                    return Result<std::uint32_t>::failure(
                        Error{
                            ErrorCode::InvalidData,
                            "BLP mipmap size exceeds representable range.",
                            std::nullopt
                        }
                    );
                };

            std::uint64_t size = 0;

            switch (format)
            {
            case TextureFormat::BC1:
            case TextureFormat::BC2:
            case TextureFormat::BC3:
            {
                const auto layout = codecs::calculateBcLayout(
                    width, height, format, static_cast<std::size_t>(maxSize));
                if (!layout)
                {
                    return overflowError();
                }
                size = layout.value().payloadSize;

                break;
            }

            case TextureFormat::BGRA8:
            {
                const auto pixelCount = w * h;

                if (pixelCount > maxSize / 4)
                {
                    return overflowError();
                }

                size = pixelCount * 4;

                break;
            }

            case TextureFormat::Indexed8:
            {
                const auto pixelCount = w * h;

                if (pixelCount > maxSize)
                {
                    return overflowError();
                }

                const auto alphaSize =
                    (pixelCount * alphaDepth + 7) / 8;

                size = pixelCount + alphaSize;

                if (size > maxSize)
                {
                    return overflowError();
                }

                break;
            }

            default:
            {
                return Result<std::uint32_t>::failure(
                    Error{
                        ErrorCode::UnsupportedFormat,
                        "Cannot calculate mipmap size for format.",
                        std::nullopt
                    }
                );
            }
            }

            return Result<std::uint32_t>::success(
                static_cast<std::uint32_t>(size)
            );
        }
    }

    Result<BlpHeader> BlpParser::parseHeader(
        std::span<const std::byte> data
    )
    {
        BinaryReader reader(data);

        BlpHeader header{};

        // Read and validate magic identifier.
        auto magic = reader.read<std::uint32_t>();

        if (!magic)
        {
            return Result<BlpHeader>::failure(std::move(magic).error());
        }

        header.magic = io::FourCC{ magic.value() };

        if (header.magic != Blp2Magic)
        {
            return Result<BlpHeader>::failure(
                Error{
                    ErrorCode::InvalidMagic,
                    "Invalid BLP2 magic identifier.",
                    0
                }
            );
        }

        // Read and validate content type.
        auto type = reader.read<std::uint32_t>();

        if (!type)
        {
            return Result<BlpHeader>::failure(std::move(type).error());
        }

        header.type = static_cast<BlpContentType>(type.value());

        if (header.type != BlpContentType::Direct)
        {
            return Result<BlpHeader>::failure(
                Error{
                    ErrorCode::UnsupportedFormat,
                    "Unsupported BLP content type.",
                    4
                }
            );
        }

        // Validate the complete header and palette.
        if (data.size() < Blp2DataOffset)
        {
            return Result<BlpHeader>::failure(
                Error{
                    ErrorCode::OutOfBounds,
                    "Incomplete BLP2 header or palette.",
                    data.size()
                }
            );
        }

        // Read encoding flags.
        header.encoding = static_cast<BlpEncoding>(reader.read<std::uint8_t>().value());
        header.alphaDepth = reader.read<std::uint8_t>().value();
        header.alphaEncoding = reader.read<std::uint8_t>().value();
        header.hasMipmaps = reader.read<std::uint8_t>().value();

        // Validate primary encoding.
        switch (header.encoding)
        {
        case BlpEncoding::Palettized:
        case BlpEncoding::Dxt:
        case BlpEncoding::Bgra:
            break;

        default:
            return Result<BlpHeader>::failure(
                Error{
                    ErrorCode::UnsupportedFormat,
                    "Unsupported BLP encoding.",
                    8
                }
            );
        }

        // Read texture dimensions.
        header.width =
            reader.read<std::uint32_t>().value();

        header.height =
            reader.read<std::uint32_t>().value();

        if (header.width == 0 || header.height == 0)
        {
            return Result<BlpHeader>::failure(
                Error{
                    ErrorCode::InvalidData,
                    "BLP texture dimensions must be nonzero.",
                    header.width == 0 ? 12u : 16u
                }
            );
        }

        // Read mipmap offsets.
        for (auto& offset : header.mipmapOffsets)
        {
            offset =
                reader.read<std::uint32_t>().value();
        }

        // Read mipmap sizes.
        for (auto& size : header.mipmapSizes)
        {
            size =
                reader.read<std::uint32_t>().value();
        }

        // Read the color palette.
        for (auto& color : header.palette)
        {
            color =
                reader.read<std::uint32_t>().value();
        }

        return Result<BlpHeader>::success(
            std::move(header)
        );
    }

    Result<assets::TextureFormat> BlpParser::classifyFormat(
            const BlpHeader& header
        )
        {
            using assets::TextureFormat;
            if (header.type != BlpContentType::Direct)
                return Result<TextureFormat>::failure(Error{ErrorCode::UnsupportedFormat, "Unsupported BLP content type.", 4});
            switch (header.encoding)
            {
            case BlpEncoding::Palettized:
            {
                switch (header.alphaDepth)
                {
                case 0:
                case 1:
                case 4:
                case 8:
                    return Result<TextureFormat>::success(
                        TextureFormat::Indexed8
                    );
                }

                break;
            }

            case BlpEncoding::Dxt:
            {
                switch (header.alphaEncoding)
                {
                case 0:
                    if (header.alphaDepth == 0 ||
                        header.alphaDepth == 1)
                    {
                        return Result<TextureFormat>::success(
                            TextureFormat::BC1
                        );
                    }

                    break;

                case 1:
                    if (header.alphaDepth == 4 ||
                        header.alphaDepth == 8)
                    {
                        return Result<TextureFormat>::success(
                            TextureFormat::BC2
                        );
                    }

                    break;

                case 7:
                    if (header.alphaDepth == 8)
                    {
                        return Result<TextureFormat>::success(
                            TextureFormat::BC3
                        );
                    }

                    break;
                }

                break;
            }

            case BlpEncoding::Bgra:
            {
                if (header.alphaDepth == 0 ||
                    header.alphaDepth == 8)
                {
                    return Result<TextureFormat>::success(
                        TextureFormat::BGRA8
                    );
                }

                break;
            }

            default:
                break;
            }

            return Result<TextureFormat>::failure(
                Error{
                    ErrorCode::UnsupportedFormat,
                    "Unsupported BLP encoding and alpha combination.",
                    8
                }
            );
        }

    Result<BlpTexture> BlpParser::parse(
        std::span<const std::byte> data
    )
    {
        return parseImpl(data, nullptr);
    }

    Result<BlpTexture> BlpParser::parseOwned(std::vector<std::byte> data)
    {
        return parseImpl(data, &data);
    }

    Result<BlpTexture> BlpParser::parseImpl(std::span<const std::byte> data, std::vector<std::byte>* owned)
    {
        // 1. Parse native metadata.

        auto headerResult = parseHeader(data);

        if (!headerResult)
        {
            return Result<BlpTexture>::failure(std::move(headerResult).error());
        }

        auto header = std::move(headerResult).value();

        // 2. Determine texture format.

        auto formatResult = classifyFormat(header);

        if (!formatResult)
        {
            return Result<BlpTexture>::failure(std::move(formatResult).error());
        }

        const auto format = formatResult.value();

        // 3. Prepare mipmap descriptors.

        std::vector<BlpMipmap> mipmaps;
        mipmaps.reserve(BlpMaxMipmaps);

        std::size_t totalPayloadSize = 0;

        bool encounteredEmptyLevel = false;

        const auto maxMipmaps = std::bit_width(
            std::max(header.width, header.height)
        );

        // 4. Validate every mipmap.

        for (std::size_t i = 0; i < BlpMaxMipmaps; ++i)
        {
            const std::size_t offset =
                header.mipmapOffsets[i];

            const std::size_t size =
                header.mipmapSizes[i];

            const std::size_t offsetField = 20 + i * 4;
            const std::size_t sizeField = 84 + i * 4;

            // An unused mipmap must have both fields zero.

            if (offset == 0 && size == 0)
            {
                encounteredEmptyLevel = true;
                continue;
            }

            if (offset == 0 || size == 0)
            {
                return Result<BlpTexture>::failure(
                    Error{
                        ErrorCode::InvalidData,
                        "Inconsistent BLP mipmap offset and size.",
                        offset == 0 ? offsetField : sizeField
                    }
                );
            }

            // Reject missing intermediate levels.

            if (encounteredEmptyLevel)
            {
                return Result<BlpTexture>::failure(
                    Error{
                        ErrorCode::InvalidData,
                        "BLP mipmap chain contains a missing level.",
                        offsetField
                    }
                );
            }

            // Reject levels beyond the 1 x 1 mipmap.

            if (i >= static_cast<std::size_t>(maxMipmaps))
            {
                return Result<BlpTexture>::failure(
                    Error{
                        ErrorCode::InvalidData,
                        "BLP contains too many mipmap levels.",
                        offsetField
                    }
                );
            }

            // Mipmap payload must not overlap the header.

            if (offset < Blp2DataOffset)
            {
                return Result<BlpTexture>::failure(
                    Error{
                        ErrorCode::InvalidData,
                        "BLP mipmap overlaps the header.",
                        offsetField
                    }
                );
            }

            // Validate the payload range without overflow.

            if (offset > data.size() ||
                size > data.size() - offset)
            {
                return Result<BlpTexture>::failure(
                    Error{
                        ErrorCode::OutOfBounds,
                        "BLP mipmap exceeds file bounds.",
                        offsetField
                    }
                );
            }

            // Calculate this mipmap's dimensions.

            const auto width =
                std::max(1u, header.width >> i);

            const auto height =
                std::max(1u, header.height >> i);

            // Independently calculate expected payload size.

            auto expectedSize = expectedMipmapSize(
                format,
                width,
                height,
                header.alphaDepth
            );

            if (!expectedSize)
            {
                auto error = std::move(expectedSize).error();
                error.offset = sizeField;

                return Result<BlpTexture>::failure(
                    std::move(error)
                );
            }

            if (size != expectedSize.value())
            {
                return Result<BlpTexture>::failure(
                    Error{
                        ErrorCode::InvalidData,
                        "BLP mipmap has an incorrect payload size.",
                        sizeField
                    }
                );
            }

            // Detect overlap with previously validated mipmaps.

            const auto end = offset + size;

            for (const auto& previous : mipmaps)
            {
                const std::size_t previousOffset =
                    header.mipmapOffsets[previous.level];

                const std::size_t previousEnd =
                    previousOffset + previous.size;

                if (offset < previousEnd &&
                    previousOffset < end)
                {
                    return Result<BlpTexture>::failure(
                        Error{
                            ErrorCode::InvalidData,
                            "BLP mipmap payloads overlap.",
                            offsetField
                        }
                    );
                }
            }

            // Protect the accumulated payload size.

            if (size >
                std::numeric_limits<std::size_t>::max()
                - totalPayloadSize)
            {
                return Result<BlpTexture>::failure(
                    Error{
                        ErrorCode::InvalidData,
                        "BLP total payload size overflow.",
                        sizeField
                    }
                );
            }

            // Store offsets relative to the owned buffer.

            mipmaps.push_back(
                BlpMipmap{
                    static_cast<std::uint32_t>(i),
                    width,
                    height,
                    totalPayloadSize,
                    size
                }
            );

            totalPayloadSize += size;
        }

        // 5. Ensure the base mipmap exists.

        if (mipmaps.empty())
        {
            return Result<BlpTexture>::failure(
                Error{
                    ErrorCode::InvalidData,
                    "BLP texture has no mipmap payloads.",
                    20
                }
            );
        }

        // 6. Allocate one contiguous payload buffer.

        std::vector<std::byte> payload;

        if (totalPayloadSize > payload.max_size())
        {
            return Result<BlpTexture>::failure(
                Error{
                    ErrorCode::InvalidData,
                    "BLP payload exceeds buffer capacity.",
                    std::nullopt
                }
            );
        }

        // In-place compaction is safe for file-ordered, nonoverlapping mips.
        // Out-of-order files retain the existing independent-copy path.
        bool ordered = owned != nullptr;
        for (std::size_t i = 1; i < mipmaps.size(); ++i)
        {
            if (header.mipmapOffsets[i] < header.mipmapOffsets[i - 1])
                ordered = false;
        }
        if (ordered)
        {
            for (const auto& mipmap : mipmaps)
                std::memmove(owned->data() + mipmap.offset,
                    owned->data() + header.mipmapOffsets[mipmap.level], mipmap.size);
            owned->resize(totalPayloadSize);
            payload = std::move(*owned);
        }
        else
        {
            payload.resize(totalPayloadSize);
            for (const auto& mipmap : mipmaps)
                std::memcpy(payload.data() + mipmap.offset,
                    data.data() + header.mipmapOffsets[mipmap.level], mipmap.size);
        }

        // 8. Construct the validated texture.

        return Result<BlpTexture>::success(
            BlpTexture(
                std::move(header),
                format,
                std::move(mipmaps),
                std::move(payload)
            )
        );
    }
}