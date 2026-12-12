#include <gtest/gtest.h>

#include "wow/rendering/m2/M2VertexCoordinateLayout.h"

namespace wow::rendering::m2
{
    namespace
    {
        using VS = M2VertexShader;
        using Source = assets::TextureCoordinateSource;
        using Slot = assets::TextureTransformSlot;

        constexpr M2VertexCoordinateLayout makeKnownLayout()
        {
            return
            {
                VS::Diffuse_T1,
                {{
                    { Source::UV0, Slot::First },
                    { Source::ConstantZero, Slot::None },
                    { Source::ConstantZero, Slot::None }
                }},
                false
            };
        }
    }

    TEST(M2VertexCoordinateLayoutTests, DefaultLayoutIsUnknown)
    {
        const M2VertexCoordinateLayout layout;

        EXPECT_EQ(layout.vertexShader, VS::Unknown);
        EXPECT_FALSE(layout.hasKnownVertexShader());
        EXPECT_FALSE(layout.hasKnownCoordinates());
        EXPECT_FALSE(layout.isRecognized());
        EXPECT_FALSE(layout.edgeFade);
    }

    TEST(M2VertexCoordinateLayoutTests, DefaultCoordinatesAreUnknown)
    {
        const M2VertexCoordinateLayout layout;

        EXPECT_EQ(layout.coordinates.size(), 3u);

        for (const auto& coordinate : layout.coordinates)
        {
            EXPECT_EQ(coordinate.source, Source::Unknown);
            EXPECT_EQ(coordinate.transformSlot, Slot::None);
        }
    }

    TEST(M2VertexCoordinateLayoutTests, KnownLayoutIsRecognized)
    {
        const auto layout = makeKnownLayout();

        EXPECT_TRUE(layout.hasKnownVertexShader());
        EXPECT_TRUE(layout.hasKnownCoordinates());
        EXPECT_TRUE(layout.isRecognized());
    }

    TEST(M2VertexCoordinateLayoutTests, ConstantZeroIsKnown)
    {
        const auto layout = makeKnownLayout();

        EXPECT_TRUE(layout.coordinates[1].hasKnownSource());
        EXPECT_TRUE(layout.coordinates[2].hasKnownSource());
        EXPECT_TRUE(layout.hasKnownCoordinates());
    }

    TEST(M2VertexCoordinateLayoutTests, UnknownCoordinatePreventsRecognition)
    {
        auto layout = makeKnownLayout();

        layout.coordinates[2].source = Source::Unknown;

        EXPECT_TRUE(layout.hasKnownVertexShader());
        EXPECT_FALSE(layout.hasKnownCoordinates());
        EXPECT_FALSE(layout.isRecognized());
    }

    TEST(M2VertexCoordinateLayoutTests, UnknownShaderPreventsRecognition)
    {
        auto layout = makeKnownLayout();

        layout.vertexShader = VS::Unknown;

        EXPECT_FALSE(layout.hasKnownVertexShader());
        EXPECT_TRUE(layout.hasKnownCoordinates());
        EXPECT_FALSE(layout.isRecognized());
    }

    TEST(M2VertexCoordinateLayoutTests, InvalidShaderEnumPreventsRecognition)
    {
        auto layout = makeKnownLayout();

        layout.vertexShader = static_cast<VS>(100);

        EXPECT_FALSE(layout.hasKnownVertexShader());
        EXPECT_FALSE(layout.isRecognized());
    }

    TEST(M2VertexCoordinateLayoutTests, DetectsEnvironmentMapping)
    {
        auto layout = makeKnownLayout();

        layout.coordinates[2] =
        {
            Source::Environment,
            Slot::None
        };

        EXPECT_TRUE(layout.usesEnvironmentMapping());
    }

    TEST(M2VertexCoordinateLayoutTests, NoEnvironmentMapping)
    {
        const auto layout = makeKnownLayout();

        EXPECT_FALSE(layout.usesEnvironmentMapping());
    }

    TEST(M2VertexCoordinateLayoutTests, DetectsFirstTransform)
    {
        const auto layout = makeKnownLayout();

        EXPECT_TRUE(layout.usesTextureTransforms());
    }

    TEST(M2VertexCoordinateLayoutTests, DetectsSecondTransform)
    {
        auto layout = makeKnownLayout();

        layout.coordinates[0] =
        {
            Source::UV1,
            Slot::Second
        };

        EXPECT_TRUE(layout.usesTextureTransforms());
    }

    TEST(M2VertexCoordinateLayoutTests, NoTextureTransforms)
    {
        auto layout = makeKnownLayout();

        layout.coordinates[0].transformSlot = Slot::None;

        EXPECT_FALSE(layout.usesTextureTransforms());
    }

    TEST(M2VertexCoordinateLayoutTests, IdenticalLayoutsCompareEqual)
    {
        EXPECT_EQ(makeKnownLayout(), makeKnownLayout());
    }

    TEST(M2VertexCoordinateLayoutTests, EqualityIncludesShader)
    {
        const auto first = makeKnownLayout();
        auto second = first;

        second.vertexShader = VS::BW_Diffuse_T1;

        EXPECT_NE(first, second);
    }

    TEST(M2VertexCoordinateLayoutTests, EqualityIncludesCoordinates)
    {
        const auto first = makeKnownLayout();
        auto second = first;

        second.coordinates[0].source = Source::UV1;

        EXPECT_NE(first, second);
    }

    TEST(M2VertexCoordinateLayoutTests, EqualityIncludesTransformSlots)
    {
        const auto first = makeKnownLayout();
        auto second = first;

        second.coordinates[0].transformSlot = Slot::None;

        EXPECT_NE(first, second);
    }

    TEST(M2VertexCoordinateLayoutTests, EqualityIncludesEdgeFade)
    {
        const auto first = makeKnownLayout();
        auto second = first;

        second.edgeFade = true;

        EXPECT_NE(first, second);
    }

    TEST(M2VertexCoordinateLayoutTests, SupportsCompileTimeEvaluation)
    {
        constexpr auto layout = makeKnownLayout();

        static_assert(layout.hasKnownVertexShader());
        static_assert(layout.hasKnownCoordinates());
        static_assert(layout.isRecognized());
        static_assert(layout.usesTextureTransforms());
        static_assert(!layout.usesEnvironmentMapping());
        static_assert(!layout.edgeFade);

        SUCCEED();
    }
}