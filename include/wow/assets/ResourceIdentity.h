#pragma once
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace wow::assets
{
    [[nodiscard]] inline bool sameResourceKey(
        std::optional<std::uint32_t> a, std::string_view aName,
        std::optional<std::uint32_t> b, std::string_view bName) noexcept
    {
        const bool an = a && *a != 0;
        const bool bn = b && *b != 0;
        return an == bn && (an ? a == b : !aName.empty() && aName == bName);
    }

    // Dataset is a caller-supplied logical namespace, never a filesystem root.
    struct ResourceIdentity
    {
        std::string dataset;
        std::optional<std::uint32_t> fileDataId;
        std::string filename;

        [[nodiscard]] bool valid() const noexcept
        {
            return !dataset.empty() &&
                ((fileDataId && *fileDataId != 0) || !filename.empty());
        }

        // Exact logical filename comparison; alias resolution belongs to W6.
        [[nodiscard]] bool sameResource(const ResourceIdentity& other) const noexcept
        {
            if (!valid() || !other.valid() || dataset != other.dataset)
                return false;
            return sameResourceKey(fileDataId, filename, other.fileDataId, other.filename);
        }
        bool operator==(const ResourceIdentity&) const = default;
    };
}
