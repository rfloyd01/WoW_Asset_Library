#pragma once

#include "wow/resource_management/ResourceCache.h"
#include "wow/resource_management/ResourceProvider.h"
#include "wow/assets/TextureAsset.h"
#include "wow/loaders/TextureLoader.h"

namespace wow::loaders
{
    // Caches decoded textures according to mipmap policy.
    // Provider and index must describe the same dataset.
    class TextureCache
    {
        using Cache = resource_management::ResourceCache<assets::TextureAsset>;

        Cache m_completeCache;
        Cache m_baseMipCache;

        std::shared_ptr<const resource_management::ResourceProvider> m_provider;

    public:
        using Result = Cache::Result;

        TextureCache(
            std::shared_ptr<const resource_management::AssetResourceIndex> index,
            std::shared_ptr<const resource_management::ResourceProvider> provider)
            : m_completeCache(index),
            m_baseMipCache(std::move(index)),
            m_provider(std::move(provider))
        {
        }

        [[nodiscard]] Result load(
            const assets::ResourceIdentity& identity,
            TextureMipPolicy mipPolicy =
            TextureMipPolicy::AllMipmaps)
        {
            using Policy = TextureMipPolicy;

            if (mipPolicy == Policy::BaseMipOnly)
            {
                // A complete mip chain can also satisfy
                // a base-mipmap request.
                auto complete =
                    m_completeCache.find(identity);

                if (!complete)
                    return complete;

                if (complete.value())
                    return complete;
            }

            auto& cache =
                mipPolicy == Policy::BaseMipOnly
                ? m_baseMipCache
                : m_completeCache;

            return cache.get(
                identity,
                [this, mipPolicy](const auto& id)
                -> core::Result<assets::TextureAsset>
                {
                    if (!m_provider)
                    {
                        return core::Result<
                            assets::TextureAsset>::failure({
                                core::ErrorCode::InvalidArgument,
                                "Missing texture provider.",
                                std::nullopt
                                });
                    }

                    return TextureLoader::load(
                        *m_provider,
                        id,
                        mipPolicy);
                });
        }

        void clear() noexcept
        {
            m_completeCache.clear();
            m_baseMipCache.clear();
        }

        [[nodiscard]] std::size_t size() const noexcept
        {
            return m_completeCache.size()
                + m_baseMipCache.size();
        }
    };
}