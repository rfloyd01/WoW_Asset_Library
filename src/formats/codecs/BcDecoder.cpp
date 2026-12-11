#include <wow/formats/codecs/BcDecoder.h>
#include <wow/io/BinaryReader.h>

#include <algorithm>
#include <limits>
#include <utility>

namespace wow::formats::codecs
{
    using assets::Image;
    using assets::Rgba8;
    using assets::TextureFormat;

    using core::Error;
    using core::ErrorCode;
    using core::Result;

    using io::BinaryReader;

    namespace
    {
        using ColorPalette = std::array<Rgba8, 4>;

        Rgba8 interpolateColor(
            const Rgba8& color0,
            const Rgba8& color1,
            unsigned int weight0,
            unsigned int weight1
        ) noexcept
        {
            const auto divisor = weight0 + weight1;

            return Rgba8{
                static_cast<std::uint8_t>(
                    (weight0 * color0.r +
                     weight1 * color1.r) / divisor
                ),
                static_cast<std::uint8_t>(
                    (weight0 * color0.g +
                     weight1 * color1.g) / divisor
                ),
                static_cast<std::uint8_t>(
                    (weight0 * color0.b +
                     weight1 * color1.b) / divisor
                ),
                255
            };
        }

        ColorPalette createColorPalette(
            std::uint16_t endpoint0,
            std::uint16_t endpoint1,
            bool forceFourColor,
            Bc1AlphaMode alphaMode
        ) noexcept
        {
            ColorPalette palette{};

            palette[0] =
                BcDecoder::decodeRgb565(endpoint0);

            palette[1] =
                BcDecoder::decodeRgb565(endpoint1);

            if (forceFourColor || endpoint0 > endpoint1)
            {
                palette[2] = interpolateColor(
                    palette[0],
                    palette[1],
                    2,
                    1
                );

                palette[3] = interpolateColor(
                    palette[0],
                    palette[1],
                    1,
                    2
                );
            }
            else
            {
                palette[2] = interpolateColor(
                    palette[0],
                    palette[1],
                    1,
                    1
                );

                palette[3] = Rgba8{
                    0,
                    0,
                    0,
                    static_cast<std::uint8_t>(
                        alphaMode == Bc1AlphaMode::OneBitAlpha
                            ? 0
                            : 255
                    )
                };
            }

            return palette;
        }

        DecodedBlock decodeColorBlock(
            std::span<const std::byte> data,
            bool forceFourColor,
            Bc1AlphaMode alphaMode
        )
        {
            BinaryReader reader(data);

            const auto endpoint0 =
                reader.read<std::uint16_t>().value();

            const auto endpoint1 =
                reader.read<std::uint16_t>().value();

            const auto indices =
                reader.read<std::uint32_t>().value();

            const auto palette = createColorPalette(
                endpoint0,
                endpoint1,
                forceFourColor,
                alphaMode
            );

            DecodedBlock pixels{};

            for (std::size_t i = 0;
                i < pixels.size();
                ++i)
            {
                const auto paletteIndex =
                    (indices >> (i * 2)) & 0x03u;

                pixels[i] = palette[paletteIndex];
            }

            return pixels;
        }

        using AlphaPalette =
            std::array<std::uint8_t, 8>;

        AlphaPalette createAlphaPalette(
            std::uint8_t endpoint0,
            std::uint8_t endpoint1
        ) noexcept
        {
            AlphaPalette palette{};

            palette[0] = endpoint0;
            palette[1] = endpoint1;

            if (endpoint0 > endpoint1)
            {
                for (unsigned int i = 1; i <= 6; ++i)
                {
                    palette[i + 1] =
                        static_cast<std::uint8_t>(
                            ((7u - i) * endpoint0 +
                                i * endpoint1) / 7u
                            );
                }
            }
            else
            {
                for (unsigned int i = 1; i <= 4; ++i)
                {
                    palette[i + 1] =
                        static_cast<std::uint8_t>(
                            ((5u - i) * endpoint0 +
                                i * endpoint1) / 5u
                            );
                }

                palette[6] = 0;
                palette[7] = 255;
            }

            return palette;
        }

        Result<std::size_t> getBlockSize(
            TextureFormat format
        )
        {
            switch (format)
            {
            case TextureFormat::BC1:
                return Result<std::size_t>::success(
                    Bc1BlockSize
                );

            case TextureFormat::BC2:
                return Result<std::size_t>::success(
                    Bc2BlockSize
                );

            case TextureFormat::BC3:
                return Result<std::size_t>::success(
                    Bc3BlockSize
                );

            default:
                return Result<std::size_t>::failure(
                    Error{
                        ErrorCode::UnsupportedFormat,
                        "Unsupported BC texture format.",
                        std::nullopt
                    }
                );
            }
        }

        Result<DecodedBlock> decodeBlock(
            std::span<const std::byte> data,
            TextureFormat format,
            Bc1AlphaMode alphaMode
        )
        {
            switch (format)
            {
            case TextureFormat::BC1:
                return BcDecoder::decodeBc1Block(
                    data,
                    alphaMode
                );

            case TextureFormat::BC2:
                return BcDecoder::decodeBc2Block(data);

            case TextureFormat::BC3:
                return BcDecoder::decodeBc3Block(data);

            default:
                return Result<DecodedBlock>::failure(
                    Error{
                        ErrorCode::UnsupportedFormat,
                        "Unsupported BC texture format.",
                        std::nullopt
                    }
                );
            }
        }
    }

    Rgba8 BcDecoder::decodeRgb565(
        std::uint16_t color
    ) noexcept
    {
        const auto red =
            (color >> 11) & 0x1Fu;

        const auto green =
            (color >> 5) & 0x3Fu;

        const auto blue =
            color & 0x1Fu;

        return Rgba8{
            static_cast<std::uint8_t>(
                (red << 3) | (red >> 2)
            ),
            static_cast<std::uint8_t>(
                (green << 2) | (green >> 4)
            ),
            static_cast<std::uint8_t>(
                (blue << 3) | (blue >> 2)
            ),
            255
        };
    }

    Result<DecodedBlock> BcDecoder::decodeBc1Block(
        std::span<const std::byte> data,
        Bc1AlphaMode alphaMode
    )
    {
        if (data.size() != Bc1BlockSize)
        {
            return Result<DecodedBlock>::failure(
                Error{
                    ErrorCode::InvalidArgument,
                    "BC1 block must contain exactly 8 bytes.",
                    std::nullopt
                }
            );
        }

        return Result<DecodedBlock>::success(
            decodeColorBlock(
                data,
                false,
                alphaMode
            )
        );
    }

    Result<DecodedBlock> BcDecoder::decodeBc2Block(
        std::span<const std::byte> data
    )
    {
        if (data.size() != Bc2BlockSize)
        {
            return Result<DecodedBlock>::failure(
                Error{
                    ErrorCode::InvalidArgument,
                    "BC2 block must contain exactly 16 bytes.",
                    std::nullopt
                }
            );
        }

        BinaryReader reader(data);

        const auto alphaBits =
            reader.read<std::uint64_t>().value();

        auto pixels = decodeColorBlock(
            data.subspan(8, 8),
            true,
            Bc1AlphaMode::Opaque
        );

        for (std::size_t i = 0;
            i < pixels.size();
            ++i)
        {
            const auto alpha =
                (alphaBits >> (i * 4)) & 0x0Fu;

            pixels[i].a =
                static_cast<std::uint8_t>(
                    alpha * 17u
                    );
        }

        return Result<DecodedBlock>::success(
            std::move(pixels)
        );
    }

    Result<DecodedBlock> BcDecoder::decodeBc3Block(
        std::span<const std::byte> data
    )
    {
        if (data.size() != Bc3BlockSize)
        {
            return Result<DecodedBlock>::failure(
                Error{
                    ErrorCode::InvalidArgument,
                    "BC3 block must contain exactly 16 bytes.",
                    std::nullopt
                }
            );
        }

        BinaryReader reader(data);

        const auto endpoint0 =
            reader.read<std::uint8_t>().value();

        const auto endpoint1 =
            reader.read<std::uint8_t>().value();

        std::uint64_t alphaIndices = 0;

        for (std::size_t i = 0; i < 6; ++i)
        {
            const auto value =
                reader.read<std::uint8_t>().value();

            alphaIndices |=
                static_cast<std::uint64_t>(value)
                << (i * 8);
        }

        const auto palette = createAlphaPalette(
            endpoint0,
            endpoint1
        );

        auto pixels = decodeColorBlock(
            data.subspan(8, 8),
            true,
            Bc1AlphaMode::Opaque
        );

        for (std::size_t i = 0;
            i < pixels.size();
            ++i)
        {
            const auto paletteIndex =
                (alphaIndices >> (i * 3)) & 0x07u;

            pixels[i].a = palette[paletteIndex];
        }

        return Result<DecodedBlock>::success(std::move(pixels));
    }

    Result<Image> BcDecoder::decodeImage(
        std::span<const std::byte> data,
        std::uint32_t width,
        std::uint32_t height,
        TextureFormat format,
        Bc1AlphaMode alphaMode
    )
    {
        if (width == 0 || height == 0)
        {
            return Result<Image>::failure(
                Error{
                    ErrorCode::InvalidArgument,
                    "BC image dimensions must be nonzero.",
                    std::nullopt
                }
            );
        }

        auto blockSizeResult = getBlockSize(format);

        if (!blockSizeResult)
        {
            return Result<Image>::failure(std::move(blockSizeResult).error());
        }

        const auto blockSize = blockSizeResult.value();

        const std::size_t imageWidth = width;
        const std::size_t imageHeight = height;

        const auto blocksX =
            imageWidth / BcBlockWidth +
            (imageWidth % BcBlockWidth != 0);

        const auto blocksY =
            imageHeight / BcBlockHeight +
            (imageHeight % BcBlockHeight != 0);

        constexpr auto maxSize =
            std::numeric_limits<std::size_t>::max();

        if (blocksX > maxSize / blocksY)
        {
            return Result<Image>::failure(
                Error{
                    ErrorCode::InvalidArgument,
                    "BC block count exceeds supported size.",
                    std::nullopt
                }
            );
        }

        const auto blockCount = blocksX * blocksY;

        if (blockCount > maxSize / blockSize)
        {
            return Result<Image>::failure(
                Error{
                    ErrorCode::InvalidArgument,
                    "BC payload size exceeds supported size.",
                    std::nullopt
                }
            );
        }

        const auto expectedSize = blockCount * blockSize;

        if (data.size() != expectedSize)
        {
            return Result<Image>::failure(
                Error{
                    ErrorCode::InvalidData,
                    "BC payload size does not match image dimensions.",
                    std::nullopt
                }
            );
        }

        auto imageResult = Image::create(width, height);

        if (!imageResult)
        {
            return Result<Image>::failure(std::move(imageResult).error());
        }

        auto image = std::move(imageResult).value();

        auto destination = image.pixels();

        for (std::size_t blockY = 0;
            blockY < blocksY;
            ++blockY)
        {
            for (std::size_t blockX = 0;
                blockX < blocksX;
                ++blockX)
            {
                const auto blockIndex =
                    blockY * blocksX + blockX;

                const auto blockOffset =
                    blockIndex * blockSize;

                auto blockResult = decodeBlock(
                    data.subspan(blockOffset, blockSize),
                    format,
                    alphaMode
                );

                if (!blockResult)
                {
                    return Result<Image>::failure(std::move(blockResult).error());
                }

                const auto& pixels = blockResult.value();

                const auto originX =
                    blockX * BcBlockWidth;

                const auto originY =
                    blockY * BcBlockHeight;

                const auto validWidth = std::min(
                    BcBlockWidth,
                    imageWidth - originX
                );

                const auto validHeight = std::min(
                    BcBlockHeight,
                    imageHeight - originY
                );

                for (std::size_t y = 0;
                    y < validHeight;
                    ++y)
                {
                    const auto sourceOffset =
                        y * BcBlockWidth;

                    const auto destinationOffset =
                        (originY + y) * imageWidth +
                        originX;

                    std::copy_n(
                        pixels.data() + sourceOffset,
                        validWidth,
                        destination.data() + destinationOffset
                    );
                }
            }
        }

        return Result<Image>::success(std::move(image));
    }
}