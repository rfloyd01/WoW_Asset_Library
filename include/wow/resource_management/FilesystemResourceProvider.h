#pragma once
#include <memory>
#include <filesystem>
#include "wow/resource_management/ResourceProvider.h"
#include "wow/resource_management/AssetResourceIndex.h"

namespace wow::resource_management
{
    class FilesystemResourceProvider final : public ResourceProvider
    {
    public:
        explicit FilesystemResourceProvider(std::shared_ptr<const AssetResourceIndex> index)
            : m_index(std::move(index)) {}
        [[nodiscard]] core::Result<BinaryResource> read(
            const assets::ResourceIdentity& identity) const override;
        [[nodiscard]] static core::Result<BinaryResource> readPath(const std::filesystem::path& path);
    private:
        std::shared_ptr<const AssetResourceIndex> m_index;
    };
}
