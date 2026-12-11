#include "wow/loaders/M2ModelLoader.h"

#include <string>
#include <string_view>
#include <utility>

#include "wow/core/Error.h"
#include "wow/io/BinaryFile.h"

#include "wow/formats/m2/M2Container.h"
#include "wow/formats/m2/M2Header.h"
#include "wow/formats/m2/M2NativeData.h"
#include "wow/formats/m2/M2Material.h"
#include "wow/formats/m2/M2Texture.h"
#include "wow/formats/m2/M2Lookup.h"

#include "wow/formats/m2/skin/SkinNativeData.h"
#include "wow/formats/m2/skin/SkinTopology.h"
#include "wow/formats/m2/skin/SkinSubmesh.h"
#include "wow/formats/m2/skin/SkinTextureUnit.h"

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
        auto native = formats::m2::parseM2NativeData(container, header);
        if (!native) return Result::failure(std::move(native).error());
        auto skin = formats::m2::skin::parseSkinNativeData(skinData);
        if (!skin) return Result::failure(std::move(skin).error());
        const auto& m = native.value();
        const auto& k = skin.value();

        // 11. Construct the assembly input.
        const assembly::M2ModelAssemblyInput input
        {
            m.header,
            m.vertices,
            k.topology,
            k.submeshes,
            k.textureUnits,
            m.materials,
            m.textures,
            m.textureLookup,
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
