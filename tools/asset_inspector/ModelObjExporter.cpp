#include "ModelObjExporter.h"

#include <iostream>
#include <string>

#include "wow/core/Error.h"

#include "wow/sources/wowexport/WowExportModelLoader.h"
#include "wow/exporters/ObjModelExporter.h"
#include "wow/exporters/m2/M2ObjExportCompatibility.h"
#include "wow/loaders/AssetLoadingContext.h"

namespace wow::tools
{
    namespace
    {
        void printError(const core::Error& error)
        {
            std::cerr
                << "Error: "
                << error.message
                << '\n';

            if (error.offset.has_value())
            {
                std::cerr
                    << "Binary offset: "
                    << error.offset.value()
                    << '\n';
            }
        }
    }

    int runModelObjExporter(
        const std::filesystem::path& m2Path,
        const std::filesystem::path& manifestPath,
        const std::filesystem::path& exportRoot,
        const std::filesystem::path& outputDirectory)
    {
        std::cout
            << "=== Native M2 Textured OBJ Export ===\n\n"
            << "M2 file:          " << m2Path << '\n'
            << "Manifest:         " << manifestPath << '\n'
            << "Export root:      " << exportRoot << '\n'
            << "Output directory: " << outputDirectory << '\n'
            << '\n';

        std::cout << "Loading native model...\n";

        loaders::AssetLoadingContext context;
        const auto loaded =
            loaders::WowExportModelLoader::load(
                m2Path,
                manifestPath,
                exportRoot, context);

        if (!loaded)
        {
            printError(loaded.error());

            std::cerr << "\nModel export: FAILED\n";

            return 1;
        }

        const auto& source = loaded.value();
        const auto& resolved = source.resolvedModel;
        const auto& model = resolved.model;

        std::cout
            << "\n=== Source Model ===\n\n"

            << "Model name:           "
            << model.name() << '\n'

            << "Model FileDataID:     "
            << source.manifest.fileDataId << '\n'

            << "Primary SKIN ID:      "
            << source.skinFileDataId << '\n'

            << "Primary SKIN path:    "
            << source.skinPath << '\n'

            << "Registered resources: "
            << source.resourceIndex->size() << '\n'

            << "Vertices:             "
            << model.vertexCount() << '\n'

            << "Indices:              "
            << model.indexCount() << '\n'

            << "Triangles:            "
            << model.triangleCount() << '\n'

            << "Sections:             "
            << model.sectionCount() << '\n'

            << "Native materials:     "
            << resolved.materialCount() << '\n'

            << "Native textures:      "
            << resolved.textureCount() << '\n'

            << "Render batches:       "
            << model.renderBatchCount() << '\n'

            << "Resolved batches:     "
            << resolved.resolvedBatchCount() << '\n'

            << "Unresolved batches:   "
            << resolved.unresolvedBatchCount() << '\n'

            << "Native bounds match:  "
            << (resolved.boundsMatchNativeHeader()
                ? "YES"
                : "NO")
            << "\n\n";

        exporters::ObjModelExportOptions options;

        options.filenameStem =
            m2Path.stem().string();

        options.geometryOptions.coordinateSystem =
            formats::obj::ObjCoordinateSystem::YUp;

        options.geometryOptions.uvChannel = 0;
        options.geometryOptions.flipV = true;

        std::cout
            << "Exporting textured OBJ package...\n";

        const auto compatibility = exporters::m2::M2ObjExportCompatibility::validate(resolved);
        if (!compatibility)
        {
            printError(compatibility.error());
            std::cerr << "\nModel export: FAILED\n";
            return 1;
        }

        const auto exported =
            exporters::ObjModelExporter::exportModel(
                model,
                context,
                outputDirectory,
                options);

        if (!exported)
        {
            printError(exported.error());

            std::cerr << "\nModel export: FAILED\n";

            return 1;
        }

        const auto& report = exported.value();

        std::cout
            << "\n=== Exported Package ===\n\n"

            << "OBJ file:       "
            << report.objPath << '\n'

            << "MTL file:       "
            << report.mtlPath << '\n'

            << "Vertices:       "
            << report.vertexCount << '\n'

            << "Indices:        "
            << report.indexCount << '\n'

            << "Triangles:      "
            << report.triangleCount << '\n'

            << "Sections:       "
            << report.sectionCount << '\n'

            << "Materials:      "
            << report.materialCount << '\n'

            << "Unique textures: "
            << report.textureCount() << '\n';

        std::size_t totalSourceBytes = 0;
        std::size_t totalDecodedBytes = 0;

        std::cout
            << "\n=== Exported Textures ===\n";

        for (const auto& texture :
            report.textureReport.textures)
        {
            totalSourceBytes += texture.sourceBytes;
            totalDecodedBytes += texture.decodedBytes;

            std::cout
                << "\nFileDataID:    "
                << texture.fileDataId << '\n'

                << "Source:        "
                << texture.sourcePath << '\n'

                << "Output:        "
                << texture.outputPath << '\n'

                << "Dimensions:    "
                << texture.width
                << " x "
                << texture.height << '\n'

                << "Source bytes:  "
                << texture.sourceBytes << '\n'

                << "Decoded bytes: "
                << texture.decodedBytes << '\n';
        }

        std::cout
            << "\n=== Export Summary ===\n\n"

            << "Generated files:      "
            << 2 + report.textureCount() << '\n'

            << "Total BLP bytes:      "
            << totalSourceBytes << '\n'

            << "Total decoded bytes:  "
            << totalDecodedBytes << '\n'

            << "\nModel export: PASSED\n";

        return 0;
    }
}