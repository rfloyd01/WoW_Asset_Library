#pragma once

#include <filesystem>

#include "wow/core/Result.h"
#include "wow/assets/ModelAsset.h"
#include "wow/exporters/ObjModelExportOptions.h"
#include "wow/exporters/ObjModelExportReport.h"

namespace wow::loaders { class AssetLoadingContext; }

namespace wow::exporters
{
    class ObjModelExporter
    {
    public:

        [[nodiscard]]
        static core::Result<ObjModelExportReport>
            exportModel(
                const assets::ModelAsset& model,
                loaders::AssetLoadingContext& context,
                const std::filesystem::path& outputDirectory,
                const ObjModelExportOptions& options);
    };
}