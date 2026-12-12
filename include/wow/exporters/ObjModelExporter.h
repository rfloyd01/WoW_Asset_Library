#pragma once

#include <filesystem>

#include "wow/core/Result.h"
#include "wow/assets/ModelAsset.h"
#include "wow/exporters/ObjExportOptions.h"
#include "wow/exporters/ObjExportReport.h"

namespace wow::loaders { class AssetLoadingContext; }

namespace wow::exporters
{
    class ObjModelExporter
    {
    public:
        // The destination must be absent or empty and exclusively owned by the caller
        // during export. A complete package is published after all staged writes succeed.

        [[nodiscard]]
        static core::Result<ObjModelExportReport>
            exportModel(
                const assets::ModelAsset& model,
                loaders::AssetLoadingContext& context,
                const std::filesystem::path& outputDirectory,
                const ObjModelExportOptions& options);
    };
}