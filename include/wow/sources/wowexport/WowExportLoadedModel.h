#pragma once

#include <cstdint>
#include <memory>
#include <filesystem>

#include "wow/assembly/ResolvedM2Model.h"
#include "wow/resource_management/AssetResourceIndex.h"
#include "wow/sources/wowexport/WowExportManifest.h"

namespace wow::sources::wowexport
{
    struct WowExportLoadedAsset
    {
        assets::ModelAsset model;
        WowExportManifest manifest;
        std::shared_ptr<const resource_management::AssetResourceIndex> resourceIndex;
        std::filesystem::path m2Path;
        std::filesystem::path skinPath;
        std::uint32_t skinFileDataId = 0;
    };

    struct WowExportLoadedModel
    {
        assembly::ResolvedM2Model resolvedModel;

        WowExportManifest manifest;
        std::shared_ptr<const resource_management::AssetResourceIndex> resourceIndex;

        std::filesystem::path m2Path;
        std::filesystem::path skinPath;

        std::uint32_t skinFileDataId = 0;
    };
}
