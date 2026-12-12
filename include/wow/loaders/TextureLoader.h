#pragma once

#include "wow/resource_management/ResourceProvider.h"
#include "wow/assets/TextureAsset.h"

namespace wow::loaders
{
    enum class TextureMipPolicy
    {
        AllMipmaps,
        BaseMipOnly
    };

    class TextureLoader
    {
    public:
        [[nodiscard]]
        static core::Result<assets::TextureAsset> load(
            const resource_management::ResourceProvider& provider,
            const assets::ResourceIdentity& id,
            TextureMipPolicy mipPolicy =
            TextureMipPolicy::AllMipmaps);
    };
}