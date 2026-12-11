#pragma once

#include <wow/formats/codecs/BcLayout.h>
#include <wow/assets/Image.h>
#include <wow/assets/Rgba8.h>
#include <wow/assets/TextureFormat.h>
#include <wow/core/Result.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

namespace wow::formats::codecs
{
    using DecodedBlock =
        std::array<assets::Rgba8, BcBlockPixelCount>;

    enum class Bc1AlphaMode
    {
        Opaque,
        OneBitAlpha
    };

    class BcDecoder
    {
    public:

        [[nodiscard]]
        static assets::Rgba8 decodeRgb565(
            std::uint16_t color
        ) noexcept;

        [[nodiscard]]
        static core::Result<DecodedBlock> decodeBc1Block(
            std::span<const std::byte> data,
            Bc1AlphaMode alphaMode
        );

        [[nodiscard]]
        static core::Result<DecodedBlock> decodeBc2Block(
            std::span<const std::byte> data
        );

        [[nodiscard]]
        static core::Result<DecodedBlock> decodeBc3Block(
            std::span<const std::byte> data
        );

        [[nodiscard]]
        static core::Result<assets::Image> decodeImage(
            std::span<const std::byte> data,
            std::uint32_t width,
            std::uint32_t height,
            assets::TextureFormat format,
            Bc1AlphaMode alphaMode = Bc1AlphaMode::Opaque
        );
    };
}