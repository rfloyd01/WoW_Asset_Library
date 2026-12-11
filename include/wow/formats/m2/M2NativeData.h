#pragma once

#include <vector>
#include <span>
#include <cstdint>
#include <cstddef>
#include "wow/core/Result.h"
#include "wow/formats/m2/M2Container.h"
#include "wow/formats/m2/M2Header.h"
#include "wow/formats/m2/M2Vertex.h"
#include "wow/formats/m2/M2Material.h"
#include "wow/formats/m2/M2Texture.h"
#include "wow/formats/m2/M2Lookup.h"

namespace wow::formats::m2
{
    // Owns the supported native records; not a complete format validator.
    struct M2NativeData
    {
        M2Header header;
        std::vector<M2Vertex> vertices;
        std::vector<M2Material> materials;
        std::vector<M2Texture> textures;
        std::vector<std::uint16_t> textureLookup;
    };

    [[nodiscard]] core::Result<M2NativeData> parseM2NativeData(const M2Container& container, const M2Header& header);

    // Parses the header and supported records from the same container.
    [[nodiscard]] core::Result<M2NativeData> parseM2NativeData(const M2Container& container);
}
