#pragma once
#include <cstdint>
#include <unordered_set>
#include "wow/sources/wowexport/WowExportManifest.h"

namespace wow::sources::wowexport
{
    enum class DependencyCategory { Texture, PrimarySkin, LodSkin };

    // Snapshot of manifest membership; never consult the global resource index.
    class ManifestDependencies
    {
        std::unordered_set<std::uint32_t> textures_, skins_, lodSkins_;
    public:
        explicit ManifestDependencies(const WowExportManifest& manifest)
        {
            for (const auto& ref : manifest.textures) textures_.insert(ref.fileDataId);
            for (const auto& ref : manifest.skins) skins_.insert(ref.fileDataId);
            for (const auto& ref : manifest.lodSkins) lodSkins_.insert(ref.fileDataId);
        }
        [[nodiscard]] bool contains(DependencyCategory category, std::uint32_t id) const
        {
            switch (category)
            {
            case DependencyCategory::Texture: return textures_.contains(id);
            case DependencyCategory::PrimarySkin: return skins_.contains(id);
            case DependencyCategory::LodSkin: return lodSkins_.contains(id);
            }
            return false;
        }
    };
}
