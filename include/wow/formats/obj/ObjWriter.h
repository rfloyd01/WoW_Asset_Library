#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <ostream>
#include <string>

#include "wow/core/Result.h"
#include "wow/assets/StaticMesh.h"
#include "wow/assets/ModelAsset.h"
#include "wow/formats/obj/ObjMaterialMapping.h"
#include "wow/formats/obj/ObjWriteOptions.h"

namespace wow::formats::obj
{
    class ObjWriter
    {
    public:
        // Geometry-only export

        [[nodiscard]]
        static core::Result<void> write(
            std::ostream& output,
            const assets::StaticMesh& mesh,
            const ObjWriteOptions& options = {});

        [[nodiscard]]
        static core::Result<void> write(
            const std::filesystem::path& path,
            const assets::StaticMesh& mesh,
            const ObjWriteOptions& options = {});

        // Validate without serializing or touching the destination.
        [[nodiscard]] static core::Result<void> validate(
            const assets::ModelAsset& model,
            const ObjMaterialMapping& mapping,
            const std::string& materialLibrary,
            const ObjWriteOptions& options = {});

        // Material-aware export

        [[nodiscard]]
        static core::Result<void> write(
            std::ostream& output,
            const assets::ModelAsset& model,
            const ObjMaterialMapping& mapping,
            const std::string& materialLibrary,
            const ObjWriteOptions& options = {});

        [[nodiscard]]
        static core::Result<void> write(
            const std::filesystem::path& path,
            const assets::ModelAsset& model,
            const ObjMaterialMapping& mapping,
            const std::string& materialLibrary,
            const ObjWriteOptions& options = {});
    };
}