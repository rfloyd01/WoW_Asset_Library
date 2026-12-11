#include "wow/formats/m2/M2NativeData.h"
#include <utility>
#include "wow/core/Error.h"

namespace wow::formats::m2
{
    core::Result<M2NativeData> parseM2NativeData(const M2Container& container, const M2Header& header)
    {
        using Result = core::Result<M2NativeData>;
        const auto modelData = container.modelData();

        // 3. Parse M2 vertices.
        auto vertexResult =
            M2VertexParser::parse(
                modelData,
                header.vertices);

        if (!vertexResult)
        {
            return Result::failure(withContext(core::rebaseError(std::move(vertexResult).error(), container.modelOffset()), "M2 vertex parsing"));
        }

        // 4. Parse native materials.
        auto materialResult =
            M2MaterialParser::parse(
                modelData,
                header.materials);

        if (!materialResult)
        {
            return Result::failure(withContext(core::rebaseError(std::move(materialResult).error(), container.modelOffset()), "M2 material parsing"));
        }

        // 5. Parse native textures.
        auto textureResult =
            M2TextureParser::parse(
                modelData,
                header.textures);

        if (!textureResult)
        {
            return Result::failure(withContext(core::rebaseError(std::move(textureResult).error(), container.modelOffset()), "M2 texture parsing"));
        }

        // 6. Parse the texture lookup table.
        auto textureLookupResult =
            M2LookupParser::parse(
                modelData,
                header.textureLookup);

        if (!textureLookupResult)
        {
            return Result::failure(withContext(core::rebaseError(std::move(textureLookupResult).error(), container.modelOffset()), "M2 texture lookup parsing"));
        }

        return Result::success(M2NativeData{header, std::move(vertexResult).value(), std::move(materialResult).value(), std::move(textureResult).value(), std::move(textureLookupResult).value()});
    }
    core::Result<M2NativeData> parseM2NativeData(const M2Container& container)
    {
        auto header = M2HeaderParser::parse(container.modelData());
        if (!header)
            return core::Result<M2NativeData>::failure(core::withContext(core::rebaseError(std::move(header).error(), container.modelOffset()), "M2 header parsing"));
        return parseM2NativeData(container, header.value());
    }
}
