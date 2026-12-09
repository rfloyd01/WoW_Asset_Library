#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

#include "wow/core/Result.h"
#include "wow/io/ArrayDescriptor.h"

namespace wow::formats::m2
{
    inline constexpr std::size_t
        M2LookupRecordSize = 2;

    class M2LookupParser
    {
    public:
        [[nodiscard]]
        static core::Result<std::vector<std::uint16_t>>
            parse(
                std::span<const std::byte> modelData,
                const io::ArrayDescriptor& descriptor);
    };
}