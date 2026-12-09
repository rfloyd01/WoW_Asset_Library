#pragma once

#include <cstddef>
#include <span>
#include <vector>

#include "wow/core/Result.h"
#include "wow/io/BinaryReader.h"

#include "wow/io/ArrayDescriptor.h"

#include "wow/formats/skin/SkinSubmesh.h"

namespace wow::formats::skin
{
    class SkinSubmeshParser
    {
    public:
        [[nodiscard]]
        static core::Result<SkinSubmesh> read(
            io::BinaryReader& reader);

        [[nodiscard]]
        static core::Result<std::vector<SkinSubmesh>>
            parse(
                std::span<const std::byte> data,
                const io::ArrayDescriptor& descriptor);
    };
}