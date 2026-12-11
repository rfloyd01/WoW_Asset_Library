#include "wow/loaders/M2ModelLoader.h"

#include <string>
#include <string_view>
#include <utility>

#include "wow/core/Error.h"
#include "wow/io/BinaryFile.h"

#include "wow/formats/m2/M2ContainerParser.h"
#include "wow/formats/m2/M2HeaderParser.h"
#include "wow/formats/m2/M2VertexParser.h"
#include "wow/formats/m2/M2MaterialParser.h"
#include "wow/formats/m2/M2TextureParser.h"
#include "wow/formats/m2/M2LookupParser.h"

#include "wow/formats/skin/SkinHeaderParser.h"
#include "wow/formats/skin/SkinTopologyParser.h"
#include "wow/formats/skin/SkinSubmeshParser.h"
#include "wow/formats/skin/SkinTextureUnitParser.h"

#include "wow/assembly/M2ModelAssemblyInput.h"
#include "wow/assembly/M2ModelAssembler.h"

namespace wow::loaders
{
    namespace
    {
        using Result = core::Result<assembly::ResolvedM2Model>;
    }

    core::Result<assembly::ResolvedM2Model>
        M2ModelLoader::load(
            std::span<const std::byte> m2Data,
            std::span<const std::byte> skinData)
    {
        // 1. Parse the M2 container.
        auto containerResult =
            formats::m2::M2ContainerParser::parse(
                m2Data);

        if (!containerResult)
        {
            return Result::failure(withContext(std::move(containerResult).error(), "M2 container parsing"));
        }

        return load(containerResult.value(), skinData);
    }

    core::Result<assembly::ResolvedM2Model> M2ModelLoader::load(
        const formats::m2::M2Container& container,
        std::span<const std::byte> skinData)
    {

        const auto modelData =
            container.modelData();

        // 2. Parse the native MD20 header.
        auto headerResult =
            formats::m2::M2HeaderParser::parse(
                modelData);

        if (!headerResult)
        {
            return Result::failure(withContext(core::rebaseError(std::move(headerResult).error(), container.modelOffset()), "M2 header parsing"));
        }

        return loadParsed(container, headerResult.value(), skinData);
    }

    core::Result<assembly::ResolvedM2Model> M2ModelLoader::loadParsed(
        const formats::m2::M2Container& container,
        const formats::m2::M2Header& header,
        std::span<const std::byte> skinData)
    {
        const auto modelData = container.modelData();

        // 3. Parse M2 vertices.
        auto vertexResult =
            formats::m2::M2VertexParser::parse(
                modelData,
                header.vertices);

        if (!vertexResult)
        {
            return Result::failure(withContext(core::rebaseError(std::move(vertexResult).error(), container.modelOffset()), "M2 vertex parsing"));
        }

        // 4. Parse native materials.
        auto materialResult =
            formats::m2::M2MaterialParser::parse(
                modelData,
                header.materials);

        if (!materialResult)
        {
            return Result::failure(withContext(core::rebaseError(std::move(materialResult).error(), container.modelOffset()), "M2 material parsing"));
        }

        // 5. Parse native textures.
        auto textureResult =
            formats::m2::M2TextureParser::parse(
                modelData,
                header.textures);

        if (!textureResult)
        {
            return Result::failure(withContext(core::rebaseError(std::move(textureResult).error(), container.modelOffset()), "M2 texture parsing"));
        }

        // 6. Parse the texture lookup table.
        auto textureLookupResult =
            formats::m2::M2LookupParser::parse(
                modelData,
                header.textureLookup);

        if (!textureLookupResult)
        {
            return Result::failure(withContext(core::rebaseError(std::move(textureLookupResult).error(), container.modelOffset()), "M2 texture lookup parsing"));
        }

        // 7. Parse the SKIN header.
        auto skinHeaderResult =
            formats::skin::SkinHeaderParser::parse(
                skinData);

        if (!skinHeaderResult)
        {
            return Result::failure(withContext(std::move(skinHeaderResult).error(), "M2 SKIN header parsing"));
        }

        const auto& skinHeader = skinHeaderResult.value();

        // 8. Parse SKIN topology.
        auto topologyResult =
            formats::skin::SkinTopologyParser::parse(
                skinData,
                skinHeader);

        if (!topologyResult)
        {
            return Result::failure(withContext(std::move(topologyResult).error(), "M2 SKIN topology parsing"));
        }

        // 9. Parse SKIN submeshes.
        auto submeshResult =
            formats::skin::SkinSubmeshParser::parse(
                skinData,
                skinHeader.submeshes);

        if (!submeshResult)
        {
            return Result::failure(withContext(std::move(submeshResult).error(), "M2 SKIN submesh parsing"));
        }

        // 10. Parse SKIN texture units.
        auto textureUnitResult =
            formats::skin::SkinTextureUnitParser::parse(
                skinData,
                skinHeader.textureUnits);

        if (!textureUnitResult)
        {
            return Result::failure(withContext(std::move(textureUnitResult).error(), "M2 SKIN texture unit parsing"));
        }

        // 11. Construct the assembly input.
        const assembly::M2ModelAssemblyInput input
        {
            header,
            vertexResult.value(),
            topologyResult.value(),
            submeshResult.value(),
            textureUnitResult.value(),
            materialResult.value(),
            textureResult.value(),
            textureLookupResult.value(),
            container.textureFileIds()
        };

        // 12. Assemble the complete static model.
        auto assemblyResult =
            assembly::M2ModelAssembler::assemble(
                input);

        if (!assemblyResult)
        {
            return Result::failure(withContext(std::move(assemblyResult).error(), "M2 model assembly"));
        }

        return assemblyResult;
    }

    core::Result<assembly::ResolvedM2Model>
        M2ModelLoader::load(
            const std::filesystem::path& m2Path,
            const std::filesystem::path& skinPath)
    {
        auto m2FileResult =
            io::BinaryFile::load(m2Path);

        if (!m2FileResult)
        {
            return Result::failure(withContext(std::move(m2FileResult).error(), "M2 file loading"));
        }

        auto skinFileResult =
            io::BinaryFile::load(skinPath);

        if (!skinFileResult)
        {
            return Result::failure(withContext(std::move(skinFileResult).error(), "SKIN file loading"));
        }

        auto container = formats::m2::M2ContainerParser::parseOwned(
            std::move(m2FileResult).value().releaseData());
        if (!container)
        {
            return Result::failure(core::withContext(
                std::move(container).error(), "M2 container parsing"));
        }
        return load(container.value(), skinFileResult.value().data());
    }
}