#include <wow/formats/blp/BlpDecoder.h>
#include <wow/codecs/bc/BcDecoder.h>

#include <cassert>
#include <cstdint>
#include <span>
#include <utility>

namespace wow::formats::blp
{
    using assets::Image;
    using assets::Rgba8;
    using assets::TextureFormat;

    using core::Error;
    using core::ErrorCode;
    using core::Result;

    using codecs::bc::BcDecoder;
    using codecs::bc::Bc1AlphaMode;

    namespace
    {
        Result<Image> decodeBgra(
            std::span<const std::byte> data,
            std::uint32_t width,
            std::uint32_t height,
            std::uint8_t alphaDepth
        )
        {
            auto imageResult = Image::create(
                width,
                height
            );

            if (!imageResult)
            {
                return Result<Image>::failure(std::move(imageResult).error());
            }

            auto image = std::move(imageResult).value();

            auto pixels = image.pixels();

            for (std::size_t i = 0;
                i < pixels.size();
                ++i)
            {
                const auto offset = i * 4;

                const auto b =
                    std::to_integer<std::uint8_t>(
                        data[offset]
                    );

                const auto g =
                    std::to_integer<std::uint8_t>(
                        data[offset + 1]
                    );

                const auto r =
                    std::to_integer<std::uint8_t>(
                        data[offset + 2]
                    );

                const auto a =
                    alphaDepth == 0
                    ? std::uint8_t{ 255 }
                    : std::to_integer<std::uint8_t>(
                        data[offset + 3]
                    );

                pixels[i] = Rgba8{ r, g, b, a };
            }

            return Result<Image>::success(
                std::move(image)
            );
        }

        std::uint8_t decodeIndexedAlpha(
            std::span<const std::byte> alphaData,
            std::size_t pixelIndex,
            std::uint8_t alphaDepth
        )
        {
            switch (alphaDepth)
            {
            case 0:
            {
                return 255;
            }

            case 1:
            {
                const auto packed =
                    std::to_integer<std::uint8_t>(
                        alphaData[pixelIndex / 8]
                    );

                const auto bitIndex =
                    pixelIndex % 8;

                const auto bit =
                    (packed >> bitIndex) & 0x01u;

                return static_cast<std::uint8_t>(
                    bit * 255u
                    );
            }

            case 4:
            {
                const auto packed =
                    std::to_integer<std::uint8_t>(
                        alphaData[pixelIndex / 2]
                    );

                const auto shift =
                    (pixelIndex % 2) * 4;

                const auto nibble =
                    (packed >> shift) & 0x0Fu;

                return static_cast<std::uint8_t>(
                    nibble * 17u
                    );
            }

            case 8:
            {
                return std::to_integer<std::uint8_t>(
                    alphaData[pixelIndex]
                );
            }

            default:
            {
                // Unreachable for a validated BlpTexture.
                assert(false && "Invalid BLP alpha depth.");

                return 0;
            }
            }
        }

        Result<Image> decodeIndexed(
            std::span<const std::byte> data,
            std::uint32_t width,
            std::uint32_t height,
            const BlpHeader& header
        )
        {
            auto imageResult = Image::create(
                width,
                height
            );

            if (!imageResult)
            {
                return Result<Image>::failure(std::move(imageResult).error());
            }

            auto image = std::move(imageResult).value();

            auto pixels = image.pixels();

            const auto pixelCount = pixels.size();

            const auto indices = data.first(pixelCount);

            const auto alphaData = data.subspan(
                pixelCount
            );

            for (std::size_t i = 0;
                i < pixelCount;
                ++i)
            {
                const auto paletteIndex =
                    std::to_integer<std::uint8_t>(
                        indices[i]
                    );

                const auto color =
                    header.palette[paletteIndex];

                const auto r =
                    static_cast<std::uint8_t>(
                        (color >> 16) & 0xFFu
                        );

                const auto g =
                    static_cast<std::uint8_t>(
                        (color >> 8) & 0xFFu
                        );

                const auto b =
                    static_cast<std::uint8_t>(
                        color & 0xFFu
                        );

                const auto a = decodeIndexedAlpha(
                    alphaData,
                    i,
                    header.alphaDepth
                );

                pixels[i] = Rgba8{ r, g, b, a };
            }

            return Result<Image>::success(
                std::move(image)
            );
        }
    }

    Result<Image> BlpDecoder::decodeMipmap(
        const BlpTexture& texture,
        std::size_t level
    )
    {
        auto dataResult = texture.mipmapData(level);

        if (!dataResult)
        {
            return Result<Image>::failure(std::move(dataResult).error());
        }

        const auto& mipmap = texture.mipmaps()[level];

        const auto data = dataResult.value();

        switch (texture.format())
        {
        case TextureFormat::BC1:
        {
            const auto alphaMode =
                texture.header().alphaDepth == 1
                ? Bc1AlphaMode::OneBitAlpha
                : Bc1AlphaMode::Opaque;

            return BcDecoder::decodeImage(
                data,
                mipmap.width,
                mipmap.height,
                TextureFormat::BC1,
                alphaMode
            );
        }

        case TextureFormat::BC2:
        case TextureFormat::BC3:
        {
            return BcDecoder::decodeImage(
                data,
                mipmap.width,
                mipmap.height,
                texture.format()
            );
        }

        case TextureFormat::BGRA8:
        {
            return decodeBgra(
                data,
                mipmap.width,
                mipmap.height,
                texture.header().alphaDepth
            );
        }

        case TextureFormat::Indexed8:
        {
            return decodeIndexed(
                data,
                mipmap.width,
                mipmap.height,
                texture.header()
            );
        }

        default:
        {
            return Result<Image>::failure(
                Error{
                    ErrorCode::UnsupportedFormat,
                    "BLP texture decoding is not supported "
                    "for this format.",
                    std::nullopt
                }
            );
        }
        }
    }
}