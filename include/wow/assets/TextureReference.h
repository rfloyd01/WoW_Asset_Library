#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include "wow/assets/ResourceIdentity.h"

namespace wow::assets
{
    struct TextureReference
    {
        std::optional<std::uint32_t> fileDataId;
        std::string filename;

        [[nodiscard]]
        bool hasFileDataId() const noexcept
        {
            return fileDataId.has_value() &&
                fileDataId.value() != 0;
        }

        [[nodiscard]]
        bool hasFilename() const noexcept
        {
            return !filename.empty();
        }

        [[nodiscard]]
        bool hasIdentity() const noexcept
        {
            return hasFileDataId() || hasFilename();
        }

        [[nodiscard]] ResourceIdentity identity(const std::string& dataset) const
        {
            return {dataset, hasFileDataId() ? fileDataId : std::nullopt, filename};
        }

        bool operator==(
            const TextureReference&) const = default;
    };
}