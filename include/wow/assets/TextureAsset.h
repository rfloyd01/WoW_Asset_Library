#pragma once

#include "wow/assets/Image.h"
#include "wow/assets/ResourceIdentity.h"
#include <utility>

namespace wow::assets
{
    // Owns decoded mip levels only, in descending resolution order.
    // A partial chain is allowed; native payloads and caching are external.
    class TextureAsset
    {
    public:
        [[nodiscard]] static core::Result<TextureAsset> create(
            ResourceIdentity identity, std::vector<Image> mipmaps);

        [[nodiscard]] const ResourceIdentity& identity() const & noexcept { return m_identity; }
        const ResourceIdentity& identity() const && = delete;
        [[nodiscard]] std::span<const Image> mipmaps() const & noexcept { return m_mipmaps; }
        std::span<const Image> mipmaps() const && = delete;
        [[nodiscard]] std::size_t mipmapCount() const noexcept { return m_mipmaps.size(); }
        [[nodiscard]] std::uint32_t width() const noexcept { return m_mipmaps.empty() ? 0 : m_mipmaps.front().width(); }
        [[nodiscard]] std::uint32_t height() const noexcept { return m_mipmaps.empty() ? 0 : m_mipmaps.front().height(); }
        [[nodiscard]] TextureFormat format() const noexcept { return TextureFormat::RGBA8; }

    private:
        TextureAsset(ResourceIdentity identity, std::vector<Image> mipmaps)
            : m_identity(std::move(identity)), m_mipmaps(std::move(mipmaps)) {}
        ResourceIdentity m_identity;
        std::vector<Image> m_mipmaps;
    };
}
