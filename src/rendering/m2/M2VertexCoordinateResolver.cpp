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

        constexpr std::size_t VertexShaderCount =
            static_cast<std::size_t>(
                VS::BW_Diffuse_T1_T2) + 1;

        constexpr std::array<
            M2VertexCoordinateLayout,
            VertexShaderCount> CoordinateLayouts
        { {
                // 0
                {
                    VS::Diffuse_T1,
                    { T1, Zero, Zero },
                    false
                },

                // 1
                {
                    VS::Diffuse_Env,
                    { Env, Zero, Zero },
                    false
                },

                // 2
                {
                    VS::Diffuse_T1_T2,
                    { T1, T2, Zero },
                    false
                },

                // 3
                {
                    VS::Diffuse_T1_Env,
                    { T1, Env, Zero },
                    false
                },

                // 4
                {
                    VS::Diffuse_Env_T1,
                    { Env, T1, Zero },
                    false
                },

                // 5
                {
                    VS::Diffuse_Env_Env,
                    { Env, Env, Zero },
                    false
                },

                // 6
                {
                    VS::Diffuse_T1_Env_T1,
                    { T1, Env, T1 },
                    false
                },

                // 7
                {
                    VS::Diffuse_T1_T1,
                    { T1, T1, Zero },
                    false
                },

                // 8
                {
                    VS::Diffuse_T1_T1_T1,
                    { T1, T1, T1 },
                    false
                },

                // 9
                {
                    VS::Diffuse_EdgeFade_T1,
                    { T1, Zero, Zero },
                    true
                },

                // 10
                {
                    VS::Diffuse_T2,
                    { T2, Zero, Zero },
                    false
                },

                // 11
                {
                    VS::Diffuse_T1_Env_T2,
                    { T1, Env, T2 },
                    false
                },

                // 12
                {
                    VS::Diffuse_EdgeFade_T1_T2,
                    { T1, T2, Zero },
                    true
                },

                // 13
                {
                    VS::Diffuse_EdgeFade_Env,
                    { Env, Zero, Zero },
                    true
                },

                // 14
                {
                    VS::Diffuse_T1_T2_T1,
                    { T1, T2, T1 },
                    false
                },

                // 15
                {
                    VS::Diffuse_T1_T2_T3,
                    { T1, T2, RawUV1 },
                    false
                },

                // 16
                {
                    VS::Color_T1_T2_T3,
                    { T2, Zero, RawUV1 },
                    false
                },

                // 17
                {
                    VS::BW_Diffuse_T1,
                    { T1, Zero, Zero },
                    false
                },

                // 18
                {
                    VS::BW_Diffuse_T1_T2,
                    { T1, Zero, Zero },
                    false
                }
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