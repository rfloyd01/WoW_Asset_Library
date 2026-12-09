#pragma once

#include <string>
#include <string_view>
#include <utility>
#include <vector>
#include "wow/io/ArrayDescriptor.h"

namespace wow::io
{
    // The callback reads one record of elementSize bytes on success.
    // Offsets are relative to the supplied data, not an enclosing file.
    template<typename T, typename ReadElement>
    core::Result<std::vector<T>> parseArray(
        std::span<const std::byte> data,
        const ArrayDescriptor& descriptor,
        std::size_t elementSize,
        std::string_view capacityMessage,
        ReadElement&& readElement,
        std::string_view resolveContext = {})
    {
        using Result = core::Result<std::vector<T>>;
        auto bytes = descriptor.resolve(data, elementSize);
        if (!bytes)
        {
            auto error = std::move(bytes).error();
            if (!resolveContext.empty())
                error = core::withContext(std::move(error), resolveContext);
            return Result::failure(std::move(error));
        }
        std::vector<T> values;
        if (descriptor.count > values.max_size())
            return Result::failure({core::ErrorCode::InvalidData,
                std::string(capacityMessage), descriptor.offset});
        values.reserve(descriptor.count);
        BinaryReader reader{bytes.value(), descriptor.offset};
        for (std::uint32_t i = 0; i < descriptor.count; ++i)
        {
            auto value = readElement(reader);
            if (!value)
                return Result::failure(std::move(value).error());
            values.push_back(std::move(value).value());
        }
        return Result::success(std::move(values));
    }
}
