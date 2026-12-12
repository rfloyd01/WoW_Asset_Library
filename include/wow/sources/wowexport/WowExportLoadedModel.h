#pragma once

#include <cstdint>
#include <memory>
#include <filesystem>

#include "wow/assembly/ResolvedM2Model.h"
#include "wow/resource_management/AssetResourceIndex.h"
#include "wow/sources/wowexport/WowExportManifest.h"

namespace wow::loaders
{
    struct WowExportLoadedAsset
    {
        assets::ModelAsset model;
        resource_management::WowExportManifest manifest;
        std::shared_ptr<const resource_management::AssetResourceIndex> resourceIndex;
        std::filesystem::path m2Path;
        std::filesystem::path skinPath;
        std::uint32_t skinFileDataId = 0;
    };

    struct WowExportLoadedModel
    {
        assembly::ResolvedM2Model resolvedModel;

        resource_management::WowExportManifest manifest;
        std::shared_ptr<const resource_management::AssetResourceIndex> resourceIndex;

        std::filesystem::path m2Path;
        std::filesystem::path skinPath;

        std::uint32_t skinFileDataId = 0;
    };
}
namespace wow::sources::wowexport
{
    using WowExportLoadedAsset = loaders::WowExportLoadedAsset;
    using WowExportLoadedModel = loaders::WowExportLoadedModel;
}
