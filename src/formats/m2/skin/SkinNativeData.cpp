#include "wow/formats/m2/skin/SkinNativeData.h"
#include <utility>
#include "wow/core/Error.h"

namespace wow::formats::m2::skin
{
    core::Result<SkinNativeData> parseSkinNativeData(std::span<const std::byte> skinData)
    {
        using Result = core::Result<SkinNativeData>;
        // 7. Parse the SKIN header.
        auto skinHeaderResult =
            SkinHeaderParser::parse(
                skinData);

        if (!skinHeaderResult)
        {
            return Result::failure(withContext(std::move(skinHeaderResult).error(), "M2 SKIN header parsing"));
        }

        const auto& skinHeader = skinHeaderResult.value();

        // 8. Parse SKIN topology.
        auto topologyResult =
            SkinTopologyParser::parse(
                skinData,
                skinHeader);

        if (!topologyResult)
        {
            return Result::failure(withContext(std::move(topologyResult).error(), "M2 SKIN topology parsing"));
        }

        // 9. Parse SKIN submeshes.
        auto submeshResult =
            SkinSubmeshParser::parse(
                skinData,
                skinHeader.submeshes);

        if (!submeshResult)
        {
            return Result::failure(withContext(std::move(submeshResult).error(), "M2 SKIN submesh parsing"));
        }

        // 10. Parse SKIN texture units.
        auto textureUnitResult =
            SkinTextureUnitParser::parse(
                skinData,
                skinHeader.textureUnits);

        if (!textureUnitResult)
        {
            return Result::failure(withContext(std::move(textureUnitResult).error(), "M2 SKIN texture unit parsing"));
        }

        return Result::success(SkinNativeData{std::move(skinHeaderResult).value(), std::move(topologyResult).value(), std::move(submeshResult).value(), std::move(textureUnitResult).value()});
    }
}
