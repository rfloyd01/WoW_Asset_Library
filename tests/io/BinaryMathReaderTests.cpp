#include <gtest/gtest.h>

#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <limits>
#include <optional>
#include <vector>

#include "wow/core/Error.h"
#include "wow/io/BinaryMathReader.h"

namespace wow::io
{
    namespace
    {
        std::vector<std::byte> makeFloatData(
            std::initializer_list<float> values)
        {
            std::vector<std::byte> data;
            data.reserve(values.size() * sizeof(float));

            for (const float value : values)
            {
                const auto bits =
                    std::bit_cast<std::uint32_t>(value);

                for (unsigned int shift = 0;
                    shift < 32;
                    shift += 8)
                {
                    data.push_back(
                        static_cast<std::byte>(
                            (bits >> shift) & 0xFFu));
                }
            }

            return data;
        }
    }

    TEST(BinaryMathReaderTests, ReadsVector2)
    {
        const auto data = makeFloatData({
            1.25f, -2.5f
            });

        BinaryReader reader(data);

        const auto result = readVector2(reader);

        ASSERT_TRUE(result);

        const math::Vector2 expected{
            1.25f, -2.5f
        };

        EXPECT_EQ(result.value(), expected);
        EXPECT_EQ(reader.position(), 8u);
        EXPECT_TRUE(reader.eof());
    }

    TEST(BinaryMathReaderTests, ReadsVector3)
    {
        const auto data = makeFloatData({
            1.25f, -2.5f, 3.75f
            });

        BinaryReader reader(data);

        const auto result = readVector3(reader);

        ASSERT_TRUE(result);

        const math::Vector3 expected{
            1.25f, -2.5f, 3.75f
        };

        EXPECT_EQ(result.value(), expected);
        EXPECT_EQ(reader.position(), 12u);
        EXPECT_TRUE(reader.eof());
    }

    TEST(BinaryMathReaderTests, ReadsBoundingBox)
    {
        const auto data = makeFloatData({
            -1.0f, -2.0f, -3.0f,
             4.0f,  5.0f,  6.0f
            });

        BinaryReader reader(data);

        const auto result = readBoundingBox(reader);

        ASSERT_TRUE(result);

        const math::BoundingBox expected{
            { -1.0f, -2.0f, -3.0f },
            {  4.0f,  5.0f,  6.0f }
        };

        EXPECT_EQ(result.value(), expected);
        EXPECT_EQ(reader.position(), 24u);
        EXPECT_TRUE(reader.eof());
    }

    TEST(BinaryMathReaderTests, RejectsIncompleteVector2)
    {
        auto data = makeFloatData({
            1.0f, 2.0f
            });

        data.pop_back();

        BinaryReader reader(data);

        const auto result = readVector2(reader);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::OutOfBounds);

        EXPECT_EQ(
            result.error().message,
            "Incomplete Vector2.");

        EXPECT_EQ(result.error().offset, 0u);
        EXPECT_EQ(reader.position(), 0u);
        EXPECT_EQ(reader.remaining(), 7u);
    }

    TEST(BinaryMathReaderTests, RejectsIncompleteVector3)
    {
        auto data = makeFloatData({
            1.0f, 2.0f, 3.0f
            });

        data.pop_back();

        BinaryReader reader(data);

        const auto result = readVector3(reader);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::OutOfBounds);

        EXPECT_EQ(
            result.error().message,
            "Incomplete Vector3.");

        EXPECT_EQ(result.error().offset, 0u);
        EXPECT_EQ(reader.position(), 0u);
        EXPECT_EQ(reader.remaining(), 11u);
    }

    TEST(BinaryMathReaderTests, RejectsIncompleteBoundingBox)
    {
        auto data = makeFloatData({
            -1.0f, -2.0f, -3.0f,
             4.0f,  5.0f,  6.0f
            });

        data.pop_back();

        BinaryReader reader(data);

        const auto result = readBoundingBox(reader);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::OutOfBounds);

        EXPECT_EQ(
            result.error().message,
            "Incomplete BoundingBox.");

        EXPECT_EQ(result.error().offset, 0u);
        EXPECT_EQ(reader.position(), 0u);
        EXPECT_EQ(reader.remaining(), 23u);
    }

    TEST(BinaryMathReaderTests, Vector2PreservesAbsoluteOffset)
    {
        const auto data = makeFloatData({
            0.0f, 1.0f
            });

        BinaryReader reader(data, 100u);

        ASSERT_TRUE(reader.skip(4));

        const auto result = readVector2(reader);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::OutOfBounds);

        EXPECT_EQ(result.error().offset, 104u);
        EXPECT_EQ(reader.position(), 4u);
        EXPECT_EQ(reader.absolutePosition(), 104u);
        EXPECT_EQ(reader.remaining(), 4u);
    }

    TEST(BinaryMathReaderTests, Vector3PreservesAbsoluteOffset)
    {
        const auto data = makeFloatData({
            0.0f, 1.0f, 2.0f
            });

        BinaryReader reader(data, 200u);

        ASSERT_TRUE(reader.skip(4));

        const auto result = readVector3(reader);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::OutOfBounds);

        EXPECT_EQ(result.error().offset, 204u);
        EXPECT_EQ(reader.position(), 4u);
        EXPECT_EQ(reader.absolutePosition(), 204u);
        EXPECT_EQ(reader.remaining(), 8u);
    }

    TEST(BinaryMathReaderTests, BoundingBoxPreservesAbsoluteOffset)
    {
        const auto data = makeFloatData({
             0.0f,
            -1.0f, -2.0f, -3.0f,
             4.0f,  5.0f
            });

        BinaryReader reader(data, 300u);

        ASSERT_TRUE(reader.skip(4));

        const auto result = readBoundingBox(reader);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::OutOfBounds);

        EXPECT_EQ(result.error().offset, 304u);
        EXPECT_EQ(reader.position(), 4u);
        EXPECT_EQ(reader.absolutePosition(), 304u);
        EXPECT_EQ(reader.remaining(), 20u);
    }

    TEST(BinaryMathReaderTests, PreservesUnknownAbsoluteOffset)
    {
        const auto data = makeFloatData({
            1.0f
            });

        BinaryReader reader(data, std::nullopt);

        const auto vector2Result = readVector2(reader);
        const auto vector3Result = readVector3(reader);
        const auto boundsResult = readBoundingBox(reader);

        ASSERT_FALSE(vector2Result);
        ASSERT_FALSE(vector3Result);
        ASSERT_FALSE(boundsResult);

        EXPECT_EQ(
            vector2Result.error().code,
            core::ErrorCode::OutOfBounds);

        EXPECT_EQ(
            vector3Result.error().code,
            core::ErrorCode::OutOfBounds);

        EXPECT_EQ(
            boundsResult.error().code,
            core::ErrorCode::OutOfBounds);

        EXPECT_FALSE(
            vector2Result.error().offset.has_value());

        EXPECT_FALSE(
            vector3Result.error().offset.has_value());

        EXPECT_FALSE(
            boundsResult.error().offset.has_value());

        EXPECT_EQ(reader.position(), 0u);
        EXPECT_EQ(reader.remaining(), 4u);
    }

    TEST(BinaryMathReaderTests, SupportsSequentialReads)
    {
        const auto data = makeFloatData({
             1.0f,  2.0f,
             3.0f,  4.0f,  5.0f,
            -6.0f, -7.0f, -8.0f,
             9.0f, 10.0f, 11.0f
            });

        BinaryReader reader(data, 100u);

        const auto vector2Result = readVector2(reader);

        ASSERT_TRUE(vector2Result);

        const math::Vector2 expectedVector2{
            1.0f, 2.0f
        };

        EXPECT_EQ(vector2Result.value(), expectedVector2);
        EXPECT_EQ(reader.position(), 8u);
        EXPECT_EQ(reader.absolutePosition(), 108u);

        const auto vector3Result = readVector3(reader);

        ASSERT_TRUE(vector3Result);

        const math::Vector3 expectedVector3{
            3.0f, 4.0f, 5.0f
        };

        EXPECT_EQ(vector3Result.value(), expectedVector3);
        EXPECT_EQ(reader.position(), 20u);
        EXPECT_EQ(reader.absolutePosition(), 120u);

        const auto boundsResult = readBoundingBox(reader);

        ASSERT_TRUE(boundsResult);

        const math::BoundingBox expectedBounds{
            { -6.0f, -7.0f, -8.0f },
            {  9.0f, 10.0f, 11.0f }
        };

        EXPECT_EQ(boundsResult.value(), expectedBounds);
        EXPECT_EQ(reader.position(), 44u);
        EXPECT_EQ(reader.absolutePosition(), 144u);
        EXPECT_TRUE(reader.eof());
    }

    TEST(BinaryMathReaderTests, PreservesNonFiniteValues)
    {
        const auto data = makeFloatData({
            std::numeric_limits<float>::quiet_NaN(),
            std::numeric_limits<float>::infinity(),
            -std::numeric_limits<float>::infinity()
            });

        BinaryReader reader(data);

        const auto result = readVector3(reader);

        ASSERT_TRUE(result);

        EXPECT_TRUE(std::isnan(result.value().x));

        EXPECT_TRUE(std::isinf(result.value().y));
        EXPECT_FALSE(std::signbit(result.value().y));

        EXPECT_TRUE(std::isinf(result.value().z));
        EXPECT_TRUE(std::signbit(result.value().z));

        EXPECT_EQ(reader.position(), 12u);
        EXPECT_TRUE(reader.eof());
    }

    TEST(BinaryMathReaderTests, PreservesInvertedBoundingBox)
    {
        const auto data = makeFloatData({
             4.0f,  5.0f,  6.0f,
            -1.0f, -2.0f, -3.0f
            });

        BinaryReader reader(data);

        const auto result = readBoundingBox(reader);

        ASSERT_TRUE(result);

        const math::BoundingBox expected{
            {  4.0f,  5.0f,  6.0f },
            { -1.0f, -2.0f, -3.0f }
        };

        EXPECT_EQ(result.value(), expected);
        EXPECT_EQ(reader.position(), 24u);
        EXPECT_TRUE(reader.eof());
    }
}