#pragma once

#include <cstdint>
#include <optional>
#include <span>
#include <vector>

#include "wow/core/Result.h"
#include "wow/assets/TextureReference.h"
#include "wow/assets/TextureSamplerState.h"
#include "wow/formats/m2/M2Texture.h"

namespace wow::rendering::m2
{
    inline constexpr std::uint32_t M2TextureFlagWrapU =
        0x00000001;

    inline constexpr std::uint32_t M2TextureFlagWrapV =
        0x00000002;

    inline constexpr std::uint32_t M2KnownTextureFlags =
        M2TextureFlagWrapU |
        M2TextureFlagWrapV;

    struct ResolvedM2Texture
    {
        assets::TextureReference reference;
        assets::TextureSamplerState sampler;

        formats::m2::M2Texture nativeTexture;

        std::optional<std::uint32_t> nativeFileDataId;

        std::uint32_t unknownFlags = 0;

        [[nodiscard]]
        bool isReplaceable() const noexcept
        {
            return nativeTexture.type != 0;
        }

        [[nodiscard]]
        bool hasUnknownFlags() const noexcept
        {
            return unknownFlags != 0;
        }

        [[nodiscard]]
        bool isFullyResolved() const noexcept
        {
            return reference.hasIdentity() &&
                !isReplaceable() &&
                !hasUnknownFlags();
        }

        bool operator==(
            const ResolvedM2Texture&) const = default;
    };

    class M2TextureResolver
    {
    public:
        [[nodiscard]]
        static ResolvedM2Texture resolve(
            const formats::m2::M2Texture& texture,
            std::optional<std::uint32_t> fileDataId =
            std::nullopt);

        [[nodiscard]]
        static core::Result<std::vector<ResolvedM2Texture>>
            resolveAll(
                std::span<const formats::m2::M2Texture> textures,
                std::span<const std::uint32_t> fileDataIds);
    };
}