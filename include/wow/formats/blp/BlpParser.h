#pragma once

#include <wow/core/Result.h>
#include <wow/formats/blp/BlpHeader.h>
#include <wow/formats/blp/BlpTexture.h>

#include <cstddef>
#include <span>
#include <vector>

namespace wow::formats::blp
{
    class BlpParser
    {
    public:

        [[nodiscard]]
        static core::Result<BlpHeader> parseHeader(
            std::span<const std::byte> data
        );

        [[nodiscard]]
        static core::Result<BlpTexture> parse(
            std::span<const std::byte> data
        );
        // Classifies encoding flags only; does not validate payloads.
        [[nodiscard]] static core::Result<assets::TextureFormat> classifyFormat(const BlpHeader& header);
        [[nodiscard]] static core::Result<BlpTexture> parseOwned(std::vector<std::byte> data);
    private:
        static core::Result<BlpTexture> parseImpl(std::span<const std::byte> data, std::vector<std::byte>* owned);
    };
}