#pragma once
#include <cstdint>
#include <optional>
#include <string>

namespace wow::assets
{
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
            const bool numeric = fileDataId && *fileDataId != 0;
            const bool otherNumeric = other.fileDataId && *other.fileDataId != 0;
            if (numeric != otherNumeric) return false;
            return numeric ? fileDataId == other.fileDataId : filename == other.filename;
        }
        bool operator==(const ResourceIdentity&) const = default;
    };
}
