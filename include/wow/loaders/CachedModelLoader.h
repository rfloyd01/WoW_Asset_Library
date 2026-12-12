#pragma once
#include <map>
#include "wow/loaders/AssetLoadingContext.h"
#include "wow/sources/wowexport/WowExportManifestLoader.h"
#include <tuple>
#include "wow/sources/wowexport/WowExportModelLoader.h"
#include "wow/io/PathUtils.h"

namespace wow::loaders
{
    // Session snapshot: clear before changing files or index registrations.
    // Distinct manifest/root inputs never reuse diagnostic results.
    class CachedModelLoader
    {
        using Path = std::filesystem::path;
        using Key = std::tuple<std::string, std::uint32_t, Path, Path>;
        AssetLoadingContext m_context;
        bool m_hasExplicitIndex;
        std::map<Key, std::shared_ptr<const WowExportLoadedModel>> m_models;
    public:
        using Result = core::Result<std::shared_ptr<const WowExportLoadedModel>>;
        explicit CachedModelLoader(std::shared_ptr<resource_management::AssetResourceIndex> index,
            std::shared_ptr<const resource_management::ResourceProvider> provider = {})
            : m_context(index, std::move(provider)), m_hasExplicitIndex(static_cast<bool>(index)) {}
        [[nodiscard]] auto& textures() noexcept { return m_context.textures(); }
        [[nodiscard]] Result load(const Path& model, const Path& manifest, const Path& root)
        {
            if (!m_hasExplicitIndex || model.empty() || manifest.empty() || root.empty())
                return Result::failure({core::ErrorCode::InvalidArgument, "Invalid model cache inputs.", std::nullopt});
            std::error_code error;
            auto a = io::normalizeAbsolutePath(model, error);
            if (error) return invalidPath();
            auto b = io::normalizeAbsolutePath(manifest, error);
            if (error) return invalidPath();
            auto c = io::normalizeAbsolutePath(root, error);
            if (error) return invalidPath();
            auto metadata = resource_management::WowExportManifestLoader::load(b,c);
            if (!metadata) return Result::failure(std::move(metadata).error());
            const assets::ResourceIdentity identity{m_context.index()->dataset(), metadata.value().fileDataId, {}};
            return loadCanonical(identity, a,b,c,std::move(metadata).value());
        }
        [[nodiscard]] Result loadIdentity(const assets::ResourceIdentity& identity, const Path& manifest, const Path& root)
        {
            if (!m_hasExplicitIndex || manifest.empty() || root.empty()) return invalidPath();
            auto canonical = m_context.index()->canonicalIdentity(identity);
            if (!canonical) return Result::failure(std::move(canonical).error());
            if (!canonical.value().fileDataId) return invalidPath();
            auto path = m_context.index()->find(*canonical.value().fileDataId);
            if (!path) return Result::failure(std::move(path).error());
            return load(path.value(), manifest, root, canonical.value());
        }
    private:
        Result load(const Path& model, const Path& manifest, const Path& root, const assets::ResourceIdentity& expected)
        {
            std::error_code error;
            auto b = io::normalizeAbsolutePath(manifest,error);
            if (error) return invalidPath();
            auto c = io::normalizeAbsolutePath(root,error);
            if (error) return invalidPath();
            auto metadata = resource_management::WowExportManifestLoader::load(b,c);
            if (!metadata) return Result::failure(std::move(metadata).error());
            if (!assets::sameResourceKey(expected.fileDataId, {}, metadata.value().fileDataId, {})) return invalidPath();
            return loadCanonical(expected,model,b,c,std::move(metadata).value());
        }
        Result loadCanonical(const assets::ResourceIdentity& id, const Path& a, const Path& b, const Path& c, resource_management::WowExportManifest metadata)
        {
            if (!id.valid() || !id.fileDataId || *id.fileDataId == 0) return invalidPath();
            auto registered = m_context.index()->find(*id.fileDataId);
            if (registered && registered.value() != a) return invalidPath();
            Key key{id.dataset,*id.fileDataId,b,c};
            if (auto it = m_models.find(key); it != m_models.end()) {
                if (!registered || it->second->m2Path != a) return invalidPath();
                return Result::success(it->second);
            }
            auto loaded = WowExportModelLoader::loadManifest(a,std::move(metadata),m_context);
            if (!loaded) return Result::failure(std::move(loaded).error());
            auto value = std::make_shared<const WowExportLoadedModel>(std::move(loaded).value());
            return Result::success(m_models.emplace(std::move(key), std::move(value)).first->second);
        }
        public:
        void clear() noexcept { m_models.clear(); m_context.clearCaches(); }
        [[nodiscard]] std::size_t size() const noexcept { return m_models.size(); }
    private:
        static Result invalidPath() { return Result::failure({core::ErrorCode::InvalidArgument, "Cannot normalize model cache path.", std::nullopt}); }
    };
}
