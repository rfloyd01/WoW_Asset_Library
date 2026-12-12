#pragma once

#include <cstdint>
#include <filesystem>
#include <string>

namespace wow::resource_management
{
    struct WowExportResourceReference
    {
        std::uint32_t fileDataId = 0;

        std::string relativePath;

        std::filesystem::path physicalPath;

        bool operator==(
            const WowExportResourceReference&) const = default;
    };
}
namespace wow::sources::wowexport
{
    using WowExportResourceReference = resource_management::WowExportResourceReference;
}
