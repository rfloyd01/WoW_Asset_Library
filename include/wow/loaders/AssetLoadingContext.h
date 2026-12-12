#pragma once
#include "wow/resource_management/FilesystemResourceProvider.h"
#include "wow/resource_management/TextureCache.h"
namespace wow::loaders {
// Caller-owned session. Clear caches before changing source contents or index mappings.
class AssetLoadingContext {
    std::shared_ptr<resource_management::AssetResourceIndex> m_index;
    std::shared_ptr<const resource_management::ResourceProvider> m_provider;
    resource_management::TextureCache m_textures;
public:
    explicit AssetLoadingContext(std::shared_ptr<resource_management::AssetResourceIndex> index = {},
        std::shared_ptr<const resource_management::ResourceProvider> provider = {})
        : m_index(index ? std::move(index) : std::make_shared<resource_management::AssetResourceIndex>()),
          m_provider(provider ? std::move(provider) : std::make_shared<resource_management::FilesystemResourceProvider>(m_index)),
          m_textures(m_index, m_provider) {}
    AssetLoadingContext(const AssetLoadingContext&) = delete;
    AssetLoadingContext& operator=(const AssetLoadingContext&) = delete;
    [[nodiscard]] const auto& index() const noexcept { return m_index; }
    [[nodiscard]] const auto& provider() const noexcept { return m_provider; }
    [[nodiscard]] auto& textures() noexcept { return m_textures; }
    void clearCaches() noexcept { m_textures.clear(); }
};
}
