#include "wow/formats/m2/M2Array.h"

#include <limits>

#include "wow/core/Error.h"

namespace wow::formats::m2
{
    core::Result<M2Array> M2Array::read(
        io::BinaryReader& reader)
    {
        if (reader.remaining() < M2ArrayDescriptorSize)
        {
            return core::Result<M2Array>::failure({
                core::ErrorCode::OutOfBounds,
                "Incomplete M2 array descriptor.",
                reader.absolutePosition()
                });
        }

        M2Array array;

        array.count =
            reader.read<std::uint32_t>().value();

        array.offset =
            reader.read<std::uint32_t>().value();

        return core::Result<M2Array>::success(array);
    }

    core::Result<std::size_t> M2Array::byteSize(
        std::size_t elementSize) const
    {
        if (elementSize == 0)
        {
            return core::Result<std::size_t>::failure({
                core::ErrorCode::InvalidArgument,
                "M2 array element size cannot be zero.",
                std::nullopt
                });
        }

        constexpr auto maxSize =
            std::numeric_limits<std::size_t>::max();

        if (count > maxSize / elementSize)
        {
            return core::Result<std::size_t>::failure({
                core::ErrorCode::InvalidData,
                "M2 array byte size exceeds size_t range.",
                offset
                });
        }

        const auto size =
            static_cast<std::size_t>(count) * elementSize;

        return core::Result<std::size_t>::success(size);
    }

    core::Result<std::span<const std::byte>>
        M2Array::resolve(
            std::span<const std::byte> data,
            std::size_t elementSize) const
    {
        const auto sizeResult = byteSize(elementSize);

        if (!sizeResult)
        {
            return core::Result<
                std::span<const std::byte>>::failure(
                    sizeResult.error());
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
                    "M2 array exceeds available data.",
                    offset
                    });
        }

        return core::Result<
            std::span<const std::byte>>::success(
                data.subspan(offset, size));
    }
}