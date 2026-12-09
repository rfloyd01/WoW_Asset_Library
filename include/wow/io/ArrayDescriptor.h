#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

#include "wow/core/Result.h"
#include "wow/io/BinaryReader.h"

namespace wow::io
{
    inline constexpr std::size_t ArrayDescriptorSize = 8;

    struct ArrayDescriptor
    {
        std::uint32_t count = 0;
        std::uint32_t offset = 0;

        [[nodiscard]]
        static core::Result<ArrayDescriptor> read(
            io::BinaryReader& reader);

        [[nodiscard]]
        constexpr bool empty() const noexcept
        {
            return count == 0;
        }

        [[nodiscard]]
        core::Result<std::size_t> byteSize(
            std::size_t elementSize) const;

        [[nodiscard]]
        core::Result<std::span<const std::byte>> resolve(
            std::span<const std::byte> data,
            std::size_t elementSize) const;

        constexpr bool operator==(
            const ArrayDescriptor&) const noexcept = default;
    };
}