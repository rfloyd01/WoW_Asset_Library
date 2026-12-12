#include "wow/loaders/M2Dependencies.h"
#include "wow/formats/m2/M2Container.h"
#include "wow/formats/m2/M2Header.h"
#include "wow/core/Error.h"

namespace wow::loaders
{
    core::Result<std::uint32_t> selectPrimarySkin(
        const formats::m2::M2Container& container,
        const formats::m2::M2Header& header)
    {
        if (header.skinProfileCount == 0)
        {
            return core::Result<std::uint32_t>::failure({
                core::ErrorCode::InvalidData,
                "M2 contains no regular skin profiles.",
                std::nullopt
                });
        }

        const auto skinIds =
            container.skinFileIds();

        if (skinIds.empty())
        {
            return core::Result<std::uint32_t>::failure({
                core::ErrorCode::UnsupportedFormat,
                "M2 contains no SFID references.",
                std::nullopt
                });
        }

        if (skinIds.size() <
            header.skinProfileCount)
        {
            return core::Result<std::uint32_t>::failure({
                core::ErrorCode::InvalidData,
                "SFID count is smaller than the "
                "regular skin profile count.",
                std::nullopt
                });
        }

        const auto primaryId =
            skinIds.front();

        if (primaryId == 0)
        {
            return core::Result<std::uint32_t>::failure({
                core::ErrorCode::InvalidData,
                "Primary SKIN FileDataID is zero.",
                std::nullopt
                });
        }

        return core::Result<std::uint32_t>::success(primaryId);
    }

    std::vector<M2TextureDependency> discoverTextureDependencies(
        const formats::m2::M2Container& container)
    {
        std::vector<M2TextureDependency> result;
        const auto ids = container.textureFileIds();
        for (std::size_t i = 0; i < ids.size(); ++i)
            if (ids[i] != 0) result.push_back({i, ids[i]});
        return result;
    }
}
