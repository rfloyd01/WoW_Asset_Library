#pragma once
#include "RegressionSnapshot.h"
#include <filesystem>
#include "wow/assets/ModelAsset.h"
#include "wow/assembly/ResolvedM2RenderBatch.h"

namespace wow::regression {
class SnapshotCapture {
public:
    static GeometrySnapshot geometry(const assets::ModelAsset& model);
    static RenderBatchSnapshot renderBatch(const assembly::ResolvedM2RenderBatch& batch, const assets::RenderBatch& commonBatch, const assets::Material& material);
    static NativeResourceSnapshot resource(const std::filesystem::path& root,
        const std::filesystem::path& file, std::string type,
        std::optional<std::uint32_t> id = std::nullopt);
    static TextureSnapshot texture(const std::filesystem::path& root,
        const std::filesystem::path& file, std::optional<std::uint32_t> id);
    // Paths are relative to root; output directory must not already exist.
    static RegressionSnapshot capture(const std::filesystem::path& root,
        const std::filesystem::path& modelRelativePath,
        const std::filesystem::path& manifestRelativePath,
        const std::filesystem::path& outputDirectory);
};
}
