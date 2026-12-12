#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <vector>

namespace wow::exporters
{
    struct ObjExportedTexture
    {
        std::uint32_t fileDataId = 0;

        std::filesystem::path sourcePath;
        std::filesystem::path outputPath;

        std::uint32_t width = 0;
        std::uint32_t height = 0;

        std::size_t sourceBytes = 0;
        std::size_t decodedBytes = 0;

        bool operator==(
            const ObjExportedTexture&) const = default;
    };

    struct ObjTextureExportReport
    {
        std::vector<ObjExportedTexture> textures;

        [[nodiscard]]
        std::size_t textureCount() const noexcept
        {
            return textures.size();
        }

        [[nodiscard]]
        bool empty() const noexcept
        {
            return textures.empty();
        }

        bool operator==(
            const ObjTextureExportReport&) const = default;
    };

    struct ObjModelExportReport
    {
        std::filesystem::path objPath;
        std::filesystem::path mtlPath;

        std::size_t vertexCount = 0;
        std::size_t indexCount = 0;
        std::size_t triangleCount = 0;

        std::size_t sectionCount = 0;
        std::size_t materialCount = 0;

        ObjTextureExportReport textureReport;

        [[nodiscard]]
        std::size_t textureCount() const noexcept
        {
            return textureReport.textureCount();
        }

        bool operator==(
            const ObjModelExportReport&) const = default;
    };
}
