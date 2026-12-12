#pragma once
#include "wow/resource_management/ResourceCache.h"
#include "wow/resource_management/ResourceProvider.h"
#include "wow/assets/TextureAsset.h"
#include "wow/formats/blp/BlpParser.h"
#include "wow/formats/blp/BlpDecoder.h"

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
                using R = core::Result<assets::TextureAsset>;
                if (!m_provider) return R::failure({core::ErrorCode::InvalidArgument, "Missing texture provider.", std::nullopt});
                auto bytes = m_provider->read(id);
                if (!bytes) return R::failure(std::move(bytes).error());
                auto native = formats::blp::BlpParser::parseOwned(std::move(bytes).value().releaseData());
                if (!native) return R::failure(std::move(native).error());
                std::vector<assets::Image> images;
                images.reserve(native.value().mipmapCount());
                for (std::size_t i = 0; i < native.value().mipmapCount(); ++i) {
                    auto image = formats::blp::BlpDecoder::decodeMipmap(native.value(), i);
                    if (!image) return R::failure(std::move(image).error());
                    images.push_back(std::move(image).value());
                }
                return assets::TextureAsset::create(id, std::move(images));
            });
        }
        void clear() noexcept { m_cache.clear(); }
        [[nodiscard]] std::size_t size() const noexcept { return m_cache.size(); }
    };
}
