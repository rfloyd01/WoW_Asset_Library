#pragma once

#include <cstddef>
#include <string>

#include "wow/assets/MaterialState.h"
#include "wow/assets/TextureSamplerState.h"
#include "wow/assets/TextureCoordinateBinding.h"

namespace wow::formats::obj
{
    struct ObjMaterial
    {
        std::string name;

        assets::MaterialState state;

        std::size_t diffuseTextureIndex = 0;

        bool useTextureAlpha = false;

        assets::TextureSamplerState sampler;

        assets::TextureCoordinateBinding coordinates;

        [[nodiscard]]
        constexpr bool isMasked() const noexcept
        {
            return state.blendMode ==
                assets::BlendMode::Masked;
        }

        bool operator==(const ObjMaterial&) const = default;
    };
}