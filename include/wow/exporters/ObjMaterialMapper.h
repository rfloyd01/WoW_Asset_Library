#pragma once

#include "wow/core/Result.h"
#include "wow/assets/ModelAsset.h"
#include "wow/formats/obj/ObjMaterialMapping.h"

namespace wow::resource_management
{
    class AssetResourceIndex;
}

namespace wow::exporters
{
    class ObjMaterialMapper
    {
    public:
        // Maps common materials to OBJ/MTL resources.
        //
        // When supplied, the resource index resolves
        // registered filename aliases before texture
        // deduplication.
        //
        // Without an index, numeric and filename-only
        // identities remain distinct.
        [[nodiscard]]
        static core::Result<formats::obj::ObjMaterialMapping>
            map(
                const assets::ModelAsset& model,
                const resource_management::AssetResourceIndex*
                index = nullptr);
    };
}