#include "wow/rendering/m2/M2MaterialResolver.h"

namespace wow::rendering::m2
{
    namespace
    {
        constexpr assets::BlendMode resolveBlendMode(
            std::uint16_t nativeMode) noexcept
        {
            switch (nativeMode)
            {
            case 0:
                return assets::BlendMode::Opaque;

            case 1:
                return assets::BlendMode::Masked;

            case 2:
                return assets::BlendMode::AlphaBlend;

            case 3:
                return assets::BlendMode::Additive;

            case 4:
                return assets::BlendMode::AlphaAdditive;

            case 5:
                return assets::BlendMode::Modulate;

            case 6:
                return assets::BlendMode::Modulate2x;

            case 7:
                return assets::BlendMode::BlendAdd;

            default:
                return assets::BlendMode::Unknown;
            }
        }
    }

    ResolvedM2Material M2MaterialResolver::resolve(
        const formats::m2::M2Material& material) noexcept
    {
        ResolvedM2Material resolved;

        resolved.nativeMaterial = material;

        auto& state = resolved.state;

        state.blendMode =
            resolveBlendMode(material.blendingMode);

        state.unlit =
            (material.flags & M2MaterialFlagUnlit) != 0;

        state.twoSided =
            (material.flags & M2MaterialFlagTwoSided) != 0;

        state.depthTest =
            (material.flags &
                M2MaterialFlagDisableDepthTest) == 0;

        state.depthWrite =
            (material.flags &
                M2MaterialFlagDisableDepthWrite) == 0;

        resolved.unknownFlags =
            static_cast<std::uint16_t>(
                material.flags & ~M2KnownMaterialFlags);

        return resolved;
    }
}