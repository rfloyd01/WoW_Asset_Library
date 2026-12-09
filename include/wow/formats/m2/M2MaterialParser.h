#pragma once

#include <cstddef>
#include <span>
#include <vector>

#include "wow/core/Result.h"
#include "wow/io/BinaryReader.h"

#include "wow/io/ArrayDescriptor.h"
#include "wow/formats/m2/M2Material.h"

namespace wow::formats::m2
{
    class M2MaterialParser
    {
    public:
        [[nodiscard]]
        static core::Result<M2Material> read(
            io::BinaryReader& reader);

        [[nodiscard]]
        static core::Result<std::vector<M2Material>>
            parse(
                std::span<const std::byte> modelData,
                const io::ArrayDescriptor& descriptor);
    };
}