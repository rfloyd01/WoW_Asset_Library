#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

#include "wow/io/ArrayDescriptor.h"

#include <span>
#include <vector>
#include "wow/core/Result.h"
#include "wow/io/BinaryReader.h"

namespace wow::formats::m2
{
    inline constexpr std::size_t
        M2TextureRecordSize = 16;

    struct M2Texture
    {
        std::uint32_t type = 0;

        std::uint32_t flags = 0;

        io::ArrayDescriptor filenameDescriptor;

        std::string filename;

        bool operator==(
            const M2Texture&) const = default;
    };

    class M2TextureParser
    {
    public:
        [[nodiscard]]
        static core::Result<M2Texture> read(
            io::BinaryReader& reader,
            std::span<const std::byte> modelData);

        [[nodiscard]]
        static core::Result<std::vector<M2Texture>>
            parse(
                std::span<const std::byte> modelData,
                const io::ArrayDescriptor& descriptor);
    };
}
