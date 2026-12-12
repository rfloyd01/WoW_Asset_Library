#include "wow/rendering/m2/M2VertexCoordinateResolver.h"

#include <array>
#include <cstddef>

namespace wow::rendering::m2
{
    namespace
    {
        using VS = M2VertexShader;
        using Source = assets::TextureCoordinateSource;
        using Slot = assets::TextureTransformSlot;
        using Binding = assets::TextureCoordinateBinding;

        constexpr Binding Zero
        {
            Source::ConstantZero,
            Slot::None
        };

        constexpr Binding T1
        {
            Source::UV0,
            Slot::First
        };

        constexpr Binding T2
        {
            Source::UV1,
            Slot::Second
        };

        constexpr Binding Env
        {
            Source::Environment,
            Slot::None
        };

        constexpr Binding RawUV1
        {
            Source::UV1,
            Slot::None
        };


        constexpr std::array<
            M2VertexCoordinateLayout,
            M2VertexShaderCount> CoordinateLayouts
        { {
#define WOW_M2_SHADER(name, id, ...) M2VertexCoordinateLayout{ VS::name, __VA_ARGS__ },
#include "wow/rendering/m2/M2VertexShaderCatalog.inc"
#undef WOW_M2_SHADER
        } };

        constexpr bool validateCoordinateLayouts() noexcept
        {
            for (std::size_t i = 0;
                i < CoordinateLayouts.size();
                ++i)
            {
                const auto& layout = CoordinateLayouts[i];

                if (static_cast<std::size_t>(
                    layout.vertexShader) != i)
                {
                    return false;
                }

                if (!layout.isRecognized())
                {
                    return false;
                }
            }

            return true;
        }

        static_assert(
            validateCoordinateLayouts(),
            "Invalid M2 vertex coordinate layout table");
    }

    M2VertexCoordinateLayout
        M2VertexCoordinateResolver::resolve(
            M2VertexShader shader) noexcept
    {
        const auto index =
            static_cast<std::size_t>(shader);

        if (index >= CoordinateLayouts.size())
        {
            M2VertexCoordinateLayout layout;

            layout.vertexShader = shader;

            return layout;
        }

        return CoordinateLayouts[index];
    }
}