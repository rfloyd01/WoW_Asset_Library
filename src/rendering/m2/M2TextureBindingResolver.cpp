#include "wow/rendering/m2/M2TextureBindingResolver.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>

#include "wow/core/Error.h"

namespace wow::rendering::m2
{
    namespace
    {
        using Resolution = M2TextureBindingResolution;
        using Result = core::Result<Resolution>;

        constexpr assets::TextureChannelUsage resolveUsage(
            const wow::rendering::m2::M2ShaderDependencies& dependencies,
            std::size_t slot) noexcept
        {
            return
            {
                dependencies.usesTextureRgb(slot),
                dependencies.usesTextureAlpha(slot)
            };
        }

        constexpr std::uint8_t declaredTextureMask(
            std::size_t textureCount) noexcept
        {
            if (textureCount >= wow::rendering::m2::M2PixelTextureSlotCount)
            {
                return 0x0F;
            }

            return static_cast<std::uint8_t>(
                (1u << textureCount) - 1u);
        }

        constexpr std::uint8_t undeclaredTextureMask(
            const wow::rendering::m2::M2ShaderDependencies& dependencies,
            std::size_t textureCount) noexcept
        {
            return static_cast<std::uint8_t>(
                dependencies.textureMask() &
                ~declaredTextureMask(textureCount));
        }

        assets::TextureCoordinateBinding resolveCoordinates(
            std::size_t slot,
            const wow::rendering::m2::M2VertexCoordinateLayout& layout,
            const wow::rendering::m2::M2PixelShaderTraits& traits) noexcept
        {
            if (!layout.isRecognized() ||
                !traits.isRecognized() ||
                slot >= traits.coordinateOutputs.size())
            {
                return {};
            }

            const auto output =
                traits.coordinateOutputs[slot];

            if (output >= layout.coordinates.size())
            {
                return {};
            }

            return layout.coordinates[output];
        }
    }

    core::Result<M2TextureBindingResolution>
        M2TextureBindingResolver::resolve(
            const formats::m2::skin::SkinTextureUnit& textureUnit,
            std::span<const std::uint16_t> textureLookup,
            std::span<const wow::rendering::m2::ResolvedM2Texture> textures,
            const assets::MaterialState& material,
            const wow::rendering::m2::M2VertexCoordinateLayout& coordinateLayout,
            const wow::rendering::m2::M2PixelShaderTraits& pixelTraits)
    {
        const std::size_t textureCount =
            textureUnit.textureCount;

        const std::size_t comboIndex =
            textureUnit.textureComboIndex;

        // Our current shader representation supports
        // a maximum of four texture sampling slots.
        if (textureCount > wow::rendering::m2::M2PixelTextureSlotCount)
        {
            return Result::failure(
                {
                    core::ErrorCode::UnsupportedFormat,
                    "M2 texture unit declares more than four textures",
                    std::nullopt
                });
        }

        // Validate the entire lookup range before
        // resolving individual bindings.
        if (textureCount != 0)
        {
            if (comboIndex > textureLookup.size() ||
                textureCount >
                textureLookup.size() - comboIndex)
            {
                return Result::failure(
                    {
                        core::ErrorCode::OutOfBounds,
                        "M2 texture combo range exceeds texture lookup table",
                        std::nullopt
                    });
            }
        }

        Resolution resolution;

        resolution.nativeTextureUnit = textureUnit;

        resolution.vertexShaderRecognized =
            coordinateLayout.isRecognized();

        resolution.pixelShaderRecognized =
            pixelTraits.isRecognized();

        resolution.blendModeRecognized =
            material.hasKnownBlendMode();

        if (resolution.pixelShaderRecognized)
        {
            resolution.allDependencies =
                pixelTraits.allCalculationDependencies();

            resolution.effectivePreviewDependencies =
                pixelTraits.effectivePreviewDependencies(
                    material.blendMode);

            resolution.undeclaredCalculationTextureMask =
                undeclaredTextureMask(
                    resolution.allDependencies,
                    textureCount);

            resolution.undeclaredPreviewTextureMask =
                undeclaredTextureMask(
                    resolution.effectivePreviewDependencies,
                    textureCount);
        }

        resolution.bindings.reserve(textureCount);

        for (std::size_t slot = 0;
            slot < textureCount;
            ++slot)
        {
            const std::size_t lookupIndex =
                comboIndex + slot;

            const std::uint16_t textureIndex =
                textureLookup[lookupIndex];

            if (textureIndex >= textures.size())
            {
                return Result::failure(
                    {
                        core::ErrorCode::OutOfBounds,

                        "M2 texture lookup entry " +
                            std::to_string(lookupIndex) +
                            " references invalid texture index " +
                            std::to_string(textureIndex),

                        std::nullopt
                    });
            }

            const auto& texture =
                textures[textureIndex];

            ResolvedM2TextureBinding resolvedBinding;

            resolvedBinding.textureLookupIndex =
                lookupIndex;

            resolvedBinding.textureIndex =
                textureIndex;

            resolvedBinding.resolvedTexture =
                texture;

            auto& binding =
                resolvedBinding.binding;

            binding.slot =
                static_cast<std::uint32_t>(slot);

            binding.reference =
                texture.reference;

            binding.sampler =
                texture.sampler;

            binding.coordinates =
                resolveCoordinates(
                    slot,
                    coordinateLayout,
                    pixelTraits);

            if (resolution.pixelShaderRecognized)
            {
                binding.diffuseUsage =
                    resolveUsage(
                        pixelTraits.diffuse,
                        slot);

                binding.discardAlphaUsage =
                    resolveUsage(
                        pixelTraits.discardAlpha,
                        slot);

                binding.specularUsage =
                    resolveUsage(
                        pixelTraits.specular,
                        slot);

            }

            resolution.bindings.push_back(
                std::move(resolvedBinding));
        }

        return Result::success(
            std::move(resolution));
    }
}
