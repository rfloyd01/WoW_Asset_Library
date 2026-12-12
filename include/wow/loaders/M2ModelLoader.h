#pragma once

#include <cstddef>
#include <filesystem>
#include <span>

#include "wow/core/Result.h"
#include "wow/assembly/ResolvedM2Model.h"

namespace wow::formats::m2
{
    class M2Container;
    struct M2Header;
}

namespace wow::loaders
{
    class M2ModelLoader
    {
    public:
        [[nodiscard]]
        static core::Result<assembly::ResolvedM2Model> load(
            std::span<const std::byte> m2Data,
            std::span<const std::byte> skinData);

        [[nodiscard]]
        static core::Result<assembly::ResolvedM2Model> load(
            const formats::m2::M2Container& container,
            std::span<const std::byte> skinData);

        [[nodiscard]]
        static core::Result<assembly::ResolvedM2Model> load(
            const std::filesystem::path& m2Path,
            const std::filesystem::path& skinPath);
        // Common-only reconstruction; native diagnostics are not retained.
        [[nodiscard]] static core::Result<assets::ModelAsset> loadAsset(
            std::span<const std::byte> m2Data, std::span<const std::byte> skinData);
        [[nodiscard]] static core::Result<assets::ModelAsset> loadAssetParsed(
            const formats::m2::M2Container& container,
            const formats::m2::M2Header& header,
            std::span<const std::byte> skinData);
        // Header must have been parsed from this container. Inputs are borrowed
        // only for the duration of the call; the result owns its data.
        [[nodiscard]]
        static core::Result<assembly::ResolvedM2Model> loadParsed(
            const formats::m2::M2Container& container,
            const formats::m2::M2Header& header,
            std::span<const std::byte> skinData);
    };
}