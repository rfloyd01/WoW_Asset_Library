#pragma once

#include <filesystem>

#include "wow/core/Result.h"
#include "wow/exporters/ObjMaterialMapping.h"
#include "wow/exporters/ObjTextureExportReport.h"
#include "wow/resource_management/AssetResourceIndex.h"

namespace wow::exporters
{
    class ObjTextureExporter
    {
    public:

        [[nodiscard]]
        static core::Result<ObjTextureExportReport>
            exportTextures(
                const ObjMaterialMapping& mapping,
                const resource_management::AssetResourceIndex& index,
                const std::filesystem::path& outputDirectory);
    };
}