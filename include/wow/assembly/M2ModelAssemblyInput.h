#pragma once

#include <cstdint>
#include <span>

#include "wow/formats/m2/M2Header.h"
#include "wow/formats/m2/M2Vertex.h"
#include "wow/formats/m2/M2Material.h"
#include "wow/formats/m2/M2Texture.h"

#include "wow/formats/m2/skin/SkinTopology.h"
#include "wow/formats/m2/skin/SkinSubmesh.h"
#include "wow/formats/m2/skin/SkinTextureUnit.h"

namespace wow::assembly
{
    struct M2ModelAssemblyInput
    {
        const formats::m2::M2Header& header;

        std::span<const formats::m2::M2Vertex> vertices;

        const formats::m2::skin::SkinTopology& topology;

        std::span<const formats::m2::skin::SkinSubmesh> submeshes;
        std::span<const formats::m2::skin::SkinTextureUnit> textureUnits;
        std::span<const formats::m2::M2Material> materials;
        std::span<const formats::m2::M2Texture> textures;
        std::span<const std::uint16_t> textureLookup;
        std::span<const std::uint32_t> textureFileIds;
    };
}
