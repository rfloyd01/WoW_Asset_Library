#pragma once

#include <filesystem>

#include "wow/core/Result.h"
#include "wow/formats/obj/ObjMaterialMapping.h"
#include "wow/exporters/ObjTextureExportReport.h"
#include "wow/resource_management/AssetResourceIndex.h"

namespace wow::loaders
{
    class AssetLoadingContext;
}

namespace wow::exporters
{
    class ObjTextureExporter
    {
    public:
        // Preferred interface. Decoded textures can be
        // reused across multiple export operations.
        [[nodiscard]]
        static core::Result<ObjTextureExportReport>
            exportTextures(
                const formats::obj::ObjMaterialMapping& mapping,
                loaders::AssetLoadingContext& context,
                const std::filesystem::path& outputDirectory);

        // Compatibility interface for existing consumers.
        [[nodiscard]]
        static core::Result<ObjTextureExportReport>
            exportTextures(
                const formats::obj::ObjMaterialMapping& mapping,
                const resource_management::AssetResourceIndex& index,
                const std::filesystem::path& outputDirectory);
    };
}