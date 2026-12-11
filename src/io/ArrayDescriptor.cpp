#include <utility>

#include "wow/io/ArrayDescriptor.h"

#include <limits>

#include "wow/core/Error.h"

namespace wow::io
{
    core::Result<ArrayDescriptor> ArrayDescriptor::read(
        io::BinaryReader& reader)
    {
        if (reader.remaining() < ArrayDescriptorSize)
        {
            return core::Result<ArrayDescriptor>::failure({
                core::ErrorCode::OutOfBounds,
                "Incomplete array descriptor.",
                reader.absolutePosition()
                });
        }

        ArrayDescriptor array;

        array.count =
            reader.read<std::uint32_t>().value();

        array.offset =
            reader.read<std::uint32_t>().value();

        return core::Result<ArrayDescriptor>::success(array);
    }

    core::Result<std::size_t> ArrayDescriptor::byteSize(
        std::size_t elementSize) const
    {
        if (elementSize == 0)
        {
            return core::Result<std::size_t>::failure({
                core::ErrorCode::InvalidArgument,
                "Array element size cannot be zero.",
                std::nullopt
                });
        }

        constexpr auto maxSize =
            std::numeric_limits<std::size_t>::max();

        if (count > maxSize / elementSize)
        {
            return core::Result<std::size_t>::failure({
                core::ErrorCode::InvalidData,
                "Array byte size exceeds size_t range.",
                offset
                });
        }

        const auto size =
            static_cast<std::size_t>(count) * elementSize;

        return core::Result<std::size_t>::success(size);
    }

    core::Result<std::span<const std::byte>>
        ArrayDescriptor::resolve(
            std::span<const std::byte> data,
            std::size_t elementSize) const
    {
        auto sizeResult = byteSize(elementSize);

        if (!sizeResult)
        {
            return core::Result<
                std::span<const std::byte>>::failure(
                    std::move(sizeResult).error());
        }

        if (empty())
        {
            return core::Result<
                std::span<const std::byte>>::success(
                    std::span<const std::byte>{});
        }

        const auto size = sizeResult.value();

        if (offset > data.size() ||
            size > data.size() - offset)
        {
            return core::Result<
                std::span<const std::byte>>::failure({
                    core::ErrorCode::OutOfBounds,
                    "Array exceeds available data.",
                    offset
                    });
        }

        return core::Result<
            std::span<const std::byte>>::success(
                data.subspan(offset, size));
    }
}