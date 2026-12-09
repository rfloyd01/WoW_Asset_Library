#pragma once

#include <cstddef>
#include <span>
#include <vector>

#include "wow/core/Result.h"
#include "wow/io/BinaryReader.h"

#include "wow/io/ArrayDescriptor.h"
#include "wow/formats/m2/M2Texture.h"

namespace wow::formats::m2
{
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