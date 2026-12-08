#include <wow/formats/tga/TgaWriter.h>

#include <cstdint>
#include <fstream>
#include <limits>
#include <utility>

namespace wow::formats::tga
{
    using assets::Image;

    using core::Error;
    using core::ErrorCode;
    using core::Result;

    namespace
    {
        constexpr std::size_t TgaHeaderSize = 18;

        constexpr std::uint32_t MaxDimension =
            std::numeric_limits<std::uint16_t>::max();

        using ByteBuffer = std::vector<std::byte>;

        void writeUint16(
            ByteBuffer& data,
            std::size_t offset,
            std::uint16_t value
        )
        {
            data[offset] = static_cast<std::byte>(
                value & 0xFFu
                );

            data[offset + 1] = static_cast<std::byte>(
                (value >> 8) & 0xFFu
                );
        }
    }

    Result<ByteBuffer> TgaWriter::encode(
        const Image& image
    )
    {
        if (image.width() == 0 ||
            image.height() == 0 ||
            image.width() > MaxDimension ||
            image.height() > MaxDimension)
        {
            return Result<ByteBuffer>::failure(
                Error{
                    ErrorCode::InvalidArgument,
                    "Image dimensions exceed TGA limits.",
                    std::nullopt
                }
            );
        }

        const auto pixelCount = image.pixelCount();

        ByteBuffer data;

        if (data.max_size() < TgaHeaderSize ||
            pixelCount >
            (data.max_size() - TgaHeaderSize) / 4)
        {
            return Result<ByteBuffer>::failure(
                Error{
                    ErrorCode::InvalidArgument,
                    "TGA image exceeds buffer capacity.",
                    std::nullopt
                }
            );
        }

        data.resize(
            TgaHeaderSize + pixelCount * 4,
            std::byte{ 0 }
        );

        // Uncompressed true-color image.
        data[2] = std::byte{ 2 };

        writeUint16(
            data,
            12,
            static_cast<std::uint16_t>(image.width())
        );

        writeUint16(
            data,
            14,
            static_cast<std::uint16_t>(image.height())
        );

        // 32 bits per pixel.
        data[16] = std::byte{ 32 };

        // Top-left origin, 8 alpha bits.
        data[17] = std::byte{ 0x28 };

        std::size_t offset = TgaHeaderSize;

        for (const auto& pixel : image.pixels())
        {
            data[offset++] =
                static_cast<std::byte>(pixel.b);

            data[offset++] =
                static_cast<std::byte>(pixel.g);

            data[offset++] =
                static_cast<std::byte>(pixel.r);

            data[offset++] =
                static_cast<std::byte>(pixel.a);
        }

        return Result<ByteBuffer>::success(
            std::move(data)
        );
    }

    Result<void> TgaWriter::write(
        const Image& image,
        const std::filesystem::path& path
    )
    {
        auto encodeResult = encode(image);

        if (!encodeResult)
        {
            return Result<void>::failure(std::move(encodeResult).error());
        }

        const auto& data = encodeResult.value();

        if (std::cmp_greater(
            data.size(),
            std::numeric_limits<std::streamsize>::max()))
        {
            return Result<void>::failure(
                Error{
                    ErrorCode::FileWriteFailed,
                    "TGA data exceeds supported stream size.",
                    std::nullopt
                }
            );
        }

        std::ofstream stream(
            path,
            std::ios::binary | std::ios::trunc
        );

        if (!stream)
        {
            return Result<void>::failure(
                Error{
                    ErrorCode::FileOpenFailed,
                    "Failed to open TGA output file.",
                    std::nullopt
                }
            );
        }

        stream.write(
            reinterpret_cast<const char*>(data.data()),
            static_cast<std::streamsize>(data.size())
        );

        stream.close();

        if (!stream)
        {
            return Result<void>::failure(
                Error{
                    ErrorCode::FileWriteFailed,
                    "Failed to write TGA output file.",
                    std::nullopt
                }
            );
        }

        return Result<void>::success();
    }
}