#pragma once

#include <vector>
#include <span>
#include <cstdint>
#include <cstddef>
#include "wow/core/Result.h"
#include "wow/formats/m2/skin/SkinHeader.h"
#include "wow/formats/m2/skin/SkinTopology.h"
#include "wow/formats/m2/skin/SkinSubmesh.h"
#include "wow/formats/m2/skin/SkinTextureUnit.h"

namespace wow::formats::m2::skin
{
    // Owns the supported native records; not a complete format validator.
    struct SkinNativeData
    {
        SkinHeader header;
        SkinTopology topology;
        std::vector<SkinSubmesh> submeshes;
        std::vector<SkinTextureUnit> textureUnits;
    };

    [[nodiscard]] core::Result<SkinNativeData> parseSkinNativeData(std::span<const std::byte> skinData);
}
