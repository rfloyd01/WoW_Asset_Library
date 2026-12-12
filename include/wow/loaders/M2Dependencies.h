#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>
#include "wow/core/Result.h"

namespace wow::formats::m2 { class M2Container; struct M2Header; }
namespace wow::loaders
{
    struct M2TextureDependency
    {
        std::size_t slot;
        std::uint32_t fileDataId;
    };

    // Native selection only; no source or manifest policy.
    [[nodiscard]] core::Result<std::uint32_t> selectPrimarySkin(
        const formats::m2::M2Container& container,
        const formats::m2::M2Header& header);

    // Physical dependencies only, retaining native slot order and duplicates.
    [[nodiscard]] std::vector<M2TextureDependency> discoverTextureDependencies(
        const formats::m2::M2Container& container);
}
