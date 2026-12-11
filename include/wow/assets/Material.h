#pragma once

#include <cstddef>
#include <vector>

#include "wow/assets/MaterialState.h"
#include "wow/assets/Shader.h"
#include "wow/assets/TextureBinding.h"

namespace wow::assets
{
    struct Material
    {
        MaterialState state{};

        Shader shader{};

        std::vector<TextureBinding> textureBindings;

        [[nodiscard]]
        std::size_t textureBindingCount() const noexcept
        {
            return textureBindings.size();
        }

        [[nodiscard]]
        bool hasTextureBindings() const noexcept
        {
            return !textureBindings.empty();
        }

        bool operator==(const Material&) const = default;
    };
}