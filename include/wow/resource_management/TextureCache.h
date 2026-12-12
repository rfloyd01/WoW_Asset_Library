#pragma once
#include "wow/resource_management/ResourceCache.h"
#include "wow/resource_management/ResourceProvider.h"
#include "wow/assets/TextureAsset.h"
#include "wow/loaders/TextureLoader.h"

namespace wow::resource_management
{
    // Caches complete decoded mip chains; provider and index must describe the same dataset.
    class TextureCache
    {
        ResourceCache<assets::TextureAsset> m_cache;
        std::shared_ptr<const ResourceProvider> m_provider;
    public:
        TextureCache(std::shared_ptr<const AssetResourceIndex> index,
                     std::shared_ptr<const ResourceProvider> provider)
            : m_cache(std::move(index)), m_provider(std::move(provider)) {}
        [[nodiscard]] auto load(const assets::ResourceIdentity& identity)
        {
            return m_cache.get(identity, [this](const auto& id) -> core::Result<assets::TextureAsset> {
                if (!m_provider) return core::Result<assets::TextureAsset>::failure({core::ErrorCode::InvalidArgument, "Missing texture provider.", std::nullopt});
                return loaders::TextureLoader::load(*m_provider, id);
            });
        }
        void clear() noexcept { m_cache.clear(); }
        [[nodiscard]] std::size_t size() const noexcept { return m_cache.size(); }
    };
}
