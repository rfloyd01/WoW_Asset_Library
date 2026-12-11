#pragma once

#include <wow/assets/TextureFormat.h>
#include <wow/core/Result.h>
#include <cstddef>
#include <cstdint>
#include <limits>

namespace wow::formats::codecs
{
    inline constexpr std::size_t BcBlockWidth = 4;
    inline constexpr std::size_t BcBlockHeight = 4;

    inline constexpr std::size_t BcBlockPixelCount =
        BcBlockWidth * BcBlockHeight;

    inline constexpr std::size_t Bc1BlockSize = 8;
    inline constexpr std::size_t Bc2BlockSize = 16;
    inline constexpr std::size_t Bc3BlockSize = 16;

    struct BcLayout
    {
        std::size_t blocksX;
        std::size_t blocksY;
        std::size_t blockSize;
        std::size_t payloadSize;
    };

    [[nodiscard]] inline core::Result<BcLayout> calculateBcLayout(
        std::uint32_t width, std::uint32_t height,
        assets::TextureFormat format,
        std::size_t maxSize = std::numeric_limits<std::size_t>::max())
    {
        using core::Error;
        using core::ErrorCode;
        using core::Result;
        using assets::TextureFormat;
        if (width == 0 || height == 0)
            return Result<BcLayout>::failure(Error{ErrorCode::InvalidArgument,
                "BC image dimensions must be nonzero.", std::nullopt});

        std::size_t blockSize = 0;
        switch (format)
        {
        case TextureFormat::BC1: blockSize = Bc1BlockSize; break;
        case TextureFormat::BC2: blockSize = Bc2BlockSize; break;
        case TextureFormat::BC3: blockSize = Bc3BlockSize; break;
        default:
            return Result<BcLayout>::failure(Error{ErrorCode::UnsupportedFormat,
                "Unsupported BC texture format.", std::nullopt});
        }
        const std::size_t blocksX = width / BcBlockWidth + (width % BcBlockWidth != 0);
        const std::size_t blocksY = height / BcBlockHeight + (height % BcBlockHeight != 0);
        if (blocksX > std::numeric_limits<std::size_t>::max() / blocksY)
            return Result<BcLayout>::failure(Error{ErrorCode::InvalidArgument,
                "BC block count exceeds supported size.", std::nullopt});
        const auto blockCount = blocksX * blocksY;
        if (blockCount > maxSize / blockSize)
            return Result<BcLayout>::failure(Error{ErrorCode::InvalidArgument,
                "BC payload size exceeds supported size.", std::nullopt});
        return Result<BcLayout>::success(BcLayout{blocksX, blocksY, blockSize,
            blockCount * blockSize});
    }
}
