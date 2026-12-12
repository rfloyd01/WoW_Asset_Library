#include "wow/resource_management/FilesystemResourceProvider.h"
#include "wow/io/BinaryFile.h"

namespace wow::resource_management
{
    using ReadResult = core::Result<BinaryResource>;
    ReadResult FilesystemResourceProvider::read(const assets::ResourceIdentity& identity) const
    {
        if (!m_index)
            return ReadResult::failure({core::ErrorCode::InvalidArgument, "Missing resource index.", std::nullopt});
        auto canonical = m_index->canonicalIdentity(identity);
        if (!canonical) return ReadResult::failure(std::move(canonical).error());
        if (!canonical.value().fileDataId)
            return ReadResult::failure({core::ErrorCode::FileNotFound, "Unregistered resource filename.", std::nullopt});
        auto path = m_index->resolve(*canonical.value().fileDataId);
        if (!path) return ReadResult::failure(std::move(path).error());
        return readPath(path.value());
    }
    ReadResult FilesystemResourceProvider::readPath(const std::filesystem::path& path)
    {
        auto file = io::BinaryFile::load(path);
        if (!file) return ReadResult::failure(std::move(file).error());
        return ReadResult::success(BinaryResource(std::move(file).value().releaseData()));
    }
}
