#include "wow/rendering/m2/M2TextureResolver.h"

#include <cstddef>
#include <string>
#include <utility>

#include "wow/core/Error.h"

namespace wow::rendering::m2
{
    ResolvedM2Texture M2TextureResolver::resolve(
        const formats::m2::M2Texture& texture,
        std::optional<std::uint32_t> fileDataId)
    {
        ResolvedM2Texture resolved;

        resolved.nativeTexture = texture;
        resolved.nativeFileDataId = fileDataId;

        if (fileDataId.has_value() &&
            fileDataId.value() != 0)
        {
            resolved.reference.fileDataId = fileDataId;
        }

        resolved.reference.filename = texture.filename;

        resolved.sampler.addressU =
            (texture.flags & M2TextureFlagWrapU) != 0
            ? assets::TextureAddressMode::Repeat
            : assets::TextureAddressMode::Clamp;

        resolved.sampler.addressV =
            (texture.flags & M2TextureFlagWrapV) != 0
            ? assets::TextureAddressMode::Repeat
            : assets::TextureAddressMode::Clamp;

        resolved.unknownFlags =
            texture.flags & ~M2KnownTextureFlags;

        return resolved;
    }

    core::Result<std::vector<ResolvedM2Texture>>
        M2TextureResolver::resolveAll(
            std::span<const formats::m2::M2Texture> textures,
            std::span<const std::uint32_t> fileDataIds)
    {
        using ResolveResult =
            core::Result<std::vector<ResolvedM2Texture>>;

        if (!fileDataIds.empty() &&
            fileDataIds.size() != textures.size())
        {
            return ResolveResult::failure(
                {
                    core::ErrorCode::InvalidData,

                    "TXID count (" +
                    std::to_string(fileDataIds.size()) +
                    ") does not match texture count (" +
                    std::to_string(textures.size()) +
                    ")",

                    std::nullopt
                });
        }

        std::vector<ResolvedM2Texture> resolved;

        if (textures.size() > resolved.max_size())
        {
            return ResolveResult::failure(
                {
                    core::ErrorCode::InvalidData,
                    "Texture count exceeds capacity",
                    std::nullopt
                });
        }

        resolved.reserve(textures.size());

        for (std::size_t i = 0; i < textures.size(); ++i)
        {
            std::optional<std::uint32_t> fileDataId;

            if (!fileDataIds.empty())
            {
                fileDataId = fileDataIds[i];
            }

            resolved.push_back(
                resolve(textures[i], fileDataId));
        }

        return ResolveResult::success(
            std::move(resolved));
    }
}