#pragma once

#include <cstddef>
#include <cstdint>

#include <span>
#include <vector>
#include "wow/core/Result.h"
#include "wow/io/BinaryReader.h"
#include "wow/io/ArrayDescriptor.h"

namespace wow::formats::m2
{
    inline constexpr std::size_t
        M2MaterialRecordSize = 4;

    struct M2Material
    {
        std::uint16_t flags = 0;

        std::uint16_t blendingMode = 0;

        constexpr bool operator==(
            const M2Material&) const noexcept = default;
    };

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
