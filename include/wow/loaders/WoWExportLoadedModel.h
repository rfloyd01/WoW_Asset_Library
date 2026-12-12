#pragma once

#include <cstdint>
#include <filesystem>

#include "wow/assembly/ResolvedM2Model.h"
#include "wow/resource_management/AssetResourceIndex.h"
#include "wow/resource_management/WowExportManifest.h"

namespace wow::loaders
{
    struct WowExportLoadedModel
    {
        assembly::ResolvedM2Model resolvedModel;

        resource_management::WowExportManifest manifest;
        resource_management::AssetResourceIndex resourceIndex;

        std::filesystem::path m2Path;
        std::filesystem::path skinPath;

        std::uint32_t skinFileDataId = 0;
    };
}