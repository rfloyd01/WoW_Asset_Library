#pragma once
#include <map>
#include <memory>
#include <tuple>
#include "wow/resource_management/AssetResourceIndex.h"

namespace wow::resource_management
{
    // Caller-owned, single-threaded cache. Clear after source/index changes.
    template<class T>
    class ResourceCache
    {
        using Key = std::tuple<std::string, std::optional<std::uint32_t>, std::string>;
        std::map<Key, std::shared_ptr<const T>> m_entries;
        std::shared_ptr<const AssetResourceIndex> m_index;
    public:
        using Result = core::Result<std::shared_ptr<const T>>;
        explicit ResourceCache(std::shared_ptr<const AssetResourceIndex> index)
            : m_index(std::move(index)) {}
        template<class Load>
        [[nodiscard]] Result get(const assets::ResourceIdentity& identity, Load&& load)
        {
            if (!m_index) return Result::failure({core::ErrorCode::InvalidArgument,
                "Cache requires a resource index.", std::nullopt});
            auto canonical = m_index->canonicalIdentity(identity);
            if (!canonical) return Result::failure(std::move(canonical).error());
            const auto& id = canonical.value();
            // Only registered numeric resources are stable cache keys.
            if (!id.fileDataId || !m_index->contains(*id.fileDataId))
                return Result::failure({core::ErrorCode::InvalidArgument,
                    "Cache requires a registered resource.", std::nullopt});
            Key key{id.dataset, id.fileDataId, id.filename};
            if (auto it = m_entries.find(key); it != m_entries.end())
                return Result::success(it->second);
            auto loaded = load(id);
            if (!loaded) return Result::failure(std::move(loaded).error());
            auto value = std::make_shared<const T>(std::move(loaded).value());
            return Result::success(m_entries.emplace(std::move(key), std::move(value)).first->second);
        }
        void clear() noexcept { m_entries.clear(); }
        [[nodiscard]] std::size_t size() const noexcept { return m_entries.size(); }
    };
}
