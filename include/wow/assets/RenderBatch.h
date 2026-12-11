#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include "wow/assets/MaterialState.h"
#include "wow/assets/Shader.h"
#include "wow/assets/TextureBinding.h"

namespace wow::assets
{
    struct RenderBatch
    {
        std::uint32_t sectionIndex = 0;

        MaterialState material{};

        std::vector<TextureBinding> textureBindings;

        Shader shader{};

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

        [[nodiscard]]
        bool referencesValidSection(
            std::size_t sectionCount) const noexcept
        {
            return sectionIndex < sectionCount;
        }

        bool operator==(
            const RenderBatch&) const = default;
    };
}