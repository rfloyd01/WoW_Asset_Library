#pragma once

#include <string>
#include <string_view>
#include <utility>
#include "wow/io/ArrayDescriptor.h"

namespace wow::io
{
    inline core::Result<void> validateArray(
        const ArrayDescriptor& array, std::span<const std::byte> data,
        std::size_t elementSize, std::size_t headerSize,
        std::string_view overlapMessage, std::string_view resolveContext)
    {
        if (!array.empty() && array.offset < headerSize)
            return core::Result<void>::failure({core::ErrorCode::InvalidData,
                std::string(overlapMessage), array.offset});
        auto result = array.resolve(data, elementSize);
        if (!result)
            return core::Result<void>::failure(
                core::withContext(std::move(result).error(), resolveContext));
        return core::Result<void>::success();
    }
}
