#include <gtest/gtest.h>

#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <span>
#include <vector>

#include "wow/core/Error.h"
#include "wow/formats/m2/M2VertexParser.h"

namespace wow::formats::m2
{
    namespace
    {
        void appendUint32(
            std::vector<std::byte>& data,
            std::uint32_t value)
        {
            for (unsigned int i = 0; i < 4; ++i)
            {
                data.push_back(
                    static_cast<std::byte>(
                        (value >> (i * 8)) & 0xFFu));
            }
        }

        void appendFloat(
            std::vector<std::byte>& data,
            float value)
        {
            appendUint32(
                data,
                std::bit_cast<std::uint32_t>(value));
        }

        void appendVertex(
            std::vector<std::byte>& data,
            const M2Vertex& vertex)
        {
            appendFloat(data, vertex.position.x);
            appendFloat(data, vertex.position.y);
            appendFloat(data, vertex.position.z);

            for (const auto weight : vertex.boneWeights)
            {
                data.push_back(
                    static_cast<std::byte>(weight));
            }

            for (const auto index : vertex.boneIndices)
            {
                data.push_back(
                    static_cast<std::byte>(index));
            }

            appendFloat(data, vertex.normal.x);
            appendFloat(data, vertex.normal.y);
            appendFloat(data, vertex.normal.z);

            for (const auto& uv : vertex.textureCoordinates)
            {
                appendFloat(data, uv.x);
                appendFloat(data, uv.y);
            }
        }

        M2Vertex makeVertex()
        {
            M2Vertex vertex;

            vertex.position = { 1.25f, -2.5f, 3.75f };

            vertex.boneWeights = { 128, 64, 32, 31 };

            vertex.boneIndices = { 1, 2, 3, 4 };

            vertex.normal = { -0.5f, 0.25f, 0.75f };

            vertex.textureCoordinates = {
                math::Vector2{0.125f, 0.875f},
                math::Vector2{2.5f, -0.25f}
            };

            return vertex;
        }
    }

    TEST(M2VertexParserTests, ReadsCompleteVertex)
    {
        const auto expected = makeVertex();

        std::vector<std::byte> data;

        appendVertex(data, expected);

        ASSERT_EQ(data.size(), 48u);

        io::BinaryReader reader{ data };

        const auto result =
            M2VertexParser::read(reader);

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value(), expected);

        EXPECT_EQ(reader.position(), 48u);
        EXPECT_TRUE(reader.eof());
    }

    TEST(M2VertexParserTests, ReadsZeroInitializedVertex)
    {
        const std::array<std::byte, 48> data{};

        io::BinaryReader reader{ data };

        const auto result =
            M2VertexParser::read(reader);

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value(), M2Vertex{});
    }

    TEST(M2VertexParserTests, PreservesPosition)
    {
        auto expected = makeVertex();

        expected.position = { -100.5f, 20.25f, -0.125f };

        std::vector<std::byte> data;

        appendVertex(data, expected);

        io::BinaryReader reader{ data };

        const auto result =
            M2VertexParser::read(reader);

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value().position,
            expected.position);
    }

    TEST(M2VertexParserTests, PreservesNonNormalizedNormal)
    {
        auto expected = makeVertex();

        expected.normal = { 2.0f, -3.0f, 4.0f };

        std::vector<std::byte> data;

        appendVertex(data, expected);

        io::BinaryReader reader{ data };

        const auto result =
            M2VertexParser::read(reader);

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value().normal,
            expected.normal);
    }

    TEST(M2VertexParserTests, PreservesRawBoneWeights)
    {
        auto expected = makeVertex();

        expected.boneWeights = { 255, 128, 1, 0 };

        std::vector<std::byte> data;

        appendVertex(data, expected);

        io::BinaryReader reader{ data };

        const auto result =
            M2VertexParser::read(reader);

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value().boneWeights,
            expected.boneWeights);
    }

    TEST(M2VertexParserTests, PreservesFullRangeBoneIndices)
    {
        auto expected = makeVertex();

        expected.boneIndices = { 0, 127, 128, 255 };

        std::vector<std::byte> data;

        appendVertex(data, expected);

        io::BinaryReader reader{ data };

        const auto result =
            M2VertexParser::read(reader);

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value().boneIndices,
            expected.boneIndices);
    }

    TEST(M2VertexParserTests, PreservesBothTextureCoordinateChannels)
    {
        auto expected = makeVertex();

        expected.textureCoordinates = {
            math::Vector2{0.25f, 0.75f},
            math::Vector2{0.625f, 0.375f}
        };

        std::vector<std::byte> data;

        appendVertex(data, expected);

        io::BinaryReader reader{ data };

        const auto result =
            M2VertexParser::read(reader);

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value().textureCoordinates,
            expected.textureCoordinates);
    }

    TEST(M2VertexParserTests, PreservesTextureCoordinatesOutsideUnitRange)
    {
        auto expected = makeVertex();

        expected.textureCoordinates = {
            math::Vector2{-2.0f, 3.0f},
            math::Vector2{4.5f, -1.25f}
        };

        std::vector<std::byte> data;

        appendVertex(data, expected);

        io::BinaryReader reader{ data };

        const auto result =
            M2VertexParser::read(reader);

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value().textureCoordinates,
            expected.textureCoordinates);
    }

    TEST(M2VertexParserTests, ReadsNativeBinaryLayout)
    {
        const std::array<std::byte, 48> data{
            // Position: 1.0, 2.0, 3.0
            std::byte{0x00}, std::byte{0x00},
            std::byte{0x80}, std::byte{0x3F},

            std::byte{0x00}, std::byte{0x00},
            std::byte{0x00}, std::byte{0x40},

            std::byte{0x00}, std::byte{0x00},
            std::byte{0x40}, std::byte{0x40},

            // Bone weights
            std::byte{255}, std::byte{0},
            std::byte{0}, std::byte{0},

            // Bone indices
            std::byte{7}, std::byte{8},
            std::byte{9}, std::byte{10},

            // Normal: 0.0, 0.0, 1.0
            std::byte{0x00}, std::byte{0x00},
            std::byte{0x00}, std::byte{0x00},

            std::byte{0x00}, std::byte{0x00},
            std::byte{0x00}, std::byte{0x00},

            std::byte{0x00}, std::byte{0x00},
            std::byte{0x80}, std::byte{0x3F},

            // UV0: 0.5, 0.25
            std::byte{0x00}, std::byte{0x00},
            std::byte{0x00}, std::byte{0x3F},

            std::byte{0x00}, std::byte{0x00},
            std::byte{0x80}, std::byte{0x3E},

            // UV1: -1.0, 2.0
            std::byte{0x00}, std::byte{0x00},
            std::byte{0x80}, std::byte{0xBF},

            std::byte{0x00}, std::byte{0x00},
            std::byte{0x00}, std::byte{0x40}
        };

        io::BinaryReader reader{ data };

        const auto result =
            M2VertexParser::read(reader);

        ASSERT_TRUE(result);

        const auto& vertex = result.value();

        EXPECT_EQ(
            vertex.position,
            (math::Vector3{ 1.0f, 2.0f, 3.0f }));

        EXPECT_EQ(
            vertex.boneWeights,
            (std::array<std::uint8_t, 4>{255, 0, 0, 0}));

        EXPECT_EQ(
            vertex.boneIndices,
            (std::array<std::uint8_t, 4>{7, 8, 9, 10}));

        EXPECT_EQ(
            vertex.normal,
            (math::Vector3{ 0.0f, 0.0f, 1.0f }));

        EXPECT_EQ(
            vertex.textureCoordinates[0],
            (math::Vector2{ 0.5f, 0.25f }));

        EXPECT_EQ(
            vertex.textureCoordinates[1],
            (math::Vector2{ -1.0f, 2.0f }));
    }

    TEST(M2VertexParserTests, ReadsVertexFromNonzeroPosition)
    {
        const auto expected = makeVertex();

        std::vector<std::byte> data(13);

        appendVertex(data, expected);

        io::BinaryReader reader{ data };

        ASSERT_TRUE(reader.seek(13));

        const auto result =
            M2VertexParser::read(reader);

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value(), expected);
        EXPECT_EQ(reader.position(), 61u);
    }

    TEST(M2VertexParserTests, ReadsConsecutiveVertices)
    {
        const auto first = makeVertex();

        auto second = makeVertex();

        second.position = { 10.0f, 20.0f, 30.0f };

        std::vector<std::byte> data;

        appendVertex(data, first);
        appendVertex(data, second);

        io::BinaryReader reader{ data };

        const auto firstResult =
            M2VertexParser::read(reader);

        const auto secondResult =
            M2VertexParser::read(reader);

        ASSERT_TRUE(firstResult);
        ASSERT_TRUE(secondResult);

        EXPECT_EQ(firstResult.value(), first);
        EXPECT_EQ(secondResult.value(), second);

        EXPECT_EQ(reader.position(), 96u);
        EXPECT_TRUE(reader.eof());
    }

    TEST(M2VertexParserTests, LeavesTrailingBytesUnread)
    {
        std::vector<std::byte> data;

        appendVertex(data, makeVertex());

        data.push_back(std::byte{ 42 });

        io::BinaryReader reader{ data };

        const auto result =
            M2VertexParser::read(reader);

        ASSERT_TRUE(result);

        EXPECT_EQ(reader.position(), 48u);
        EXPECT_EQ(reader.remaining(), 1u);

        const auto trailing =
            reader.read<std::uint8_t>();

        ASSERT_TRUE(trailing);

        EXPECT_EQ(trailing.value(), 42u);
    }

    TEST(M2VertexParserTests, RejectsEveryTruncatedRecordLength)
    {
        for (std::size_t size = 0; size < 48; ++size)
        {
            SCOPED_TRACE(size);

            const std::vector<std::byte> data(size);

            io::BinaryReader reader{ data };

            const auto result =
                M2VertexParser::read(reader);

            ASSERT_FALSE(result);

            EXPECT_EQ(
                result.error().code,
                core::ErrorCode::OutOfBounds);

            EXPECT_EQ(reader.position(), 0u);
        }
    }

    TEST(M2VertexParserTests, FailedReadPreservesNonzeroPosition)
    {
        const std::array<std::byte, 60> data{};

        io::BinaryReader reader{ data };

        ASSERT_TRUE(reader.seek(13));

        const auto result =
            M2VertexParser::read(reader);

        ASSERT_FALSE(result);

        EXPECT_EQ(reader.position(), 13u);
        EXPECT_EQ(reader.remaining(), 47u);

        ASSERT_TRUE(result.error().offset);

        EXPECT_EQ(
            result.error().offset.value(),
            13u);
    }

    TEST(M2VertexParserTests, ParsesSingleVertexArray)
    {
        const auto expected = makeVertex();

        std::vector<std::byte> data;

        appendVertex(data, expected);

        const io::ArrayDescriptor descriptor{ 1, 0 };

        const auto result =
            M2VertexParser::parse(data, descriptor);

        ASSERT_TRUE(result);
        ASSERT_EQ(result.value().size(), 1u);

        EXPECT_EQ(result.value()[0], expected);
    }

    TEST(M2VertexParserTests, ParsesMultipleVertices)
    {
        auto first = makeVertex();
        auto second = makeVertex();
        auto third = makeVertex();

        first.position.x = 10.0f;
        second.position.x = 20.0f;
        third.position.x = 30.0f;

        std::vector<std::byte> data;

        appendVertex(data, first);
        appendVertex(data, second);
        appendVertex(data, third);

        const io::ArrayDescriptor descriptor{ 3, 0 };

        const auto result =
            M2VertexParser::parse(data, descriptor);

        ASSERT_TRUE(result);
        ASSERT_EQ(result.value().size(), 3u);

        EXPECT_EQ(result.value()[0], first);
        EXPECT_EQ(result.value()[1], second);
        EXPECT_EQ(result.value()[2], third);
    }

    TEST(M2VertexParserTests, ParsesArrayAtNonzeroOffset)
    {
        const auto expected = makeVertex();

        std::vector<std::byte> data(496);

        appendVertex(data, expected);

        const io::ArrayDescriptor descriptor{ 1, 496 };

        const auto result =
            M2VertexParser::parse(data, descriptor);

        ASSERT_TRUE(result);
        ASSERT_EQ(result.value().size(), 1u);

        EXPECT_EQ(result.value()[0], expected);
    }

    TEST(M2VertexParserTests, ParsesEmptyVertexArray)
    {
        const std::array<std::byte, 304> data{};

        const io::ArrayDescriptor descriptor{ 0, 0 };

        const auto result =
            M2VertexParser::parse(data, descriptor);

        ASSERT_TRUE(result);

        EXPECT_TRUE(result.value().empty());
    }

    TEST(M2VertexParserTests, EmptyArrayIgnoresInvalidOffset)
    {
        const io::ArrayDescriptor descriptor{ 0, 0xFFFFFFFFu };

        const auto result =
            M2VertexParser::parse(
                std::span<const std::byte>{},
                descriptor);

        ASSERT_TRUE(result);

        EXPECT_TRUE(result.value().empty());
    }

    TEST(M2VertexParserTests, PreservesDuplicateVertices)
    {
        const auto expected = makeVertex();

        std::vector<std::byte> data;

        appendVertex(data, expected);
        appendVertex(data, expected);

        const io::ArrayDescriptor descriptor{ 2, 0 };

        const auto result =
            M2VertexParser::parse(data, descriptor);

        ASSERT_TRUE(result);
        ASSERT_EQ(result.value().size(), 2u);

        EXPECT_EQ(result.value()[0], expected);
        EXPECT_EQ(result.value()[1], expected);
    }

    TEST(M2VertexParserTests, ParsedVerticesOwnTheirData)
    {
        const auto expected = makeVertex();

        const auto result = [&]()
            {
                std::vector<std::byte> data;

                appendVertex(data, expected);

                return M2VertexParser::parse(
                    data,
                    io::ArrayDescriptor{ 1, 0 });
            }();

        ASSERT_TRUE(result);
        ASSERT_EQ(result.value().size(), 1u);

        EXPECT_EQ(result.value()[0], expected);
    }

    TEST(M2VertexParserTests, IgnoresDataOutsideVertexArray)
    {
        const auto expected = makeVertex();

        std::vector<std::byte> data(16);

        appendVertex(data, expected);

        data.resize(128, std::byte{ 0xFF });

        const io::ArrayDescriptor descriptor{ 1, 16 };

        const auto result =
            M2VertexParser::parse(data, descriptor);

        ASSERT_TRUE(result);
        ASSERT_EQ(result.value().size(), 1u);

        EXPECT_EQ(result.value()[0], expected);
    }

    TEST(M2VertexParserTests, ParsesRockSizedVertexArray)
    {
        std::vector<std::byte> data(496);

        for (std::uint32_t i = 0; i < 191; ++i)
        {
            auto vertex = makeVertex();

            vertex.position.x = static_cast<float>(i);

            appendVertex(data, vertex);
        }

        ASSERT_EQ(data.size(), 9664u);

        const io::ArrayDescriptor descriptor{ 191, 496 };

        const auto result =
            M2VertexParser::parse(data, descriptor);

        ASSERT_TRUE(result);
        ASSERT_EQ(result.value().size(), 191u);

        for (std::size_t i = 0; i < 191; ++i)
        {
            SCOPED_TRACE(i);

            EXPECT_FLOAT_EQ(
                result.value()[i].position.x,
                static_cast<float>(i));
        }
    }

    TEST(M2VertexParserTests, RejectsTruncatedVertexArray)
    {
        const std::array<std::byte, 95> data{};

        const io::ArrayDescriptor descriptor{ 2, 0 };

        const auto result =
            M2VertexParser::parse(data, descriptor);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::OutOfBounds);
    }

    TEST(M2VertexParserTests, RejectsOffsetBeyondData)
    {
        const std::array<std::byte, 48> data{};

        const io::ArrayDescriptor descriptor{ 1, 100 };

        const auto result =
            M2VertexParser::parse(data, descriptor);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::OutOfBounds);

        ASSERT_TRUE(result.error().offset);

        EXPECT_EQ(
            result.error().offset.value(),
            100u);
    }

    TEST(M2VertexParserTests, RejectsNonemptyArrayAtEndOfData)
    {
        const std::array<std::byte, 48> data{};

        const io::ArrayDescriptor descriptor{ 1, 48 };

        const auto result =
            M2VertexParser::parse(data, descriptor);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::OutOfBounds);
    }

    TEST(M2VertexParserTests, RejectsNonemptyArrayAgainstEmptyData)
    {
        const io::ArrayDescriptor descriptor{ 1, 0 };

        const auto result =
            M2VertexParser::parse(
                std::span<const std::byte>{},
                descriptor);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::OutOfBounds);
    }

    TEST(M2VertexParserTests, RejectsExcessiveVertexCount)
    {
        const std::array<std::byte, 48> data{};

        const io::ArrayDescriptor descriptor{
            std::numeric_limits<std::uint32_t>::max(),
            0
        };

        const auto result =
            M2VertexParser::parse(data, descriptor);

        ASSERT_FALSE(result);

        EXPECT_TRUE(
            result.error().code ==
            core::ErrorCode::OutOfBounds ||
            result.error().code ==
            core::ErrorCode::InvalidData);
    }

    TEST(M2VertexParserTests, RejectsMaximumOffset)
    {
        const std::array<std::byte, 48> data{};

        const io::ArrayDescriptor descriptor{ 1, 0xFFFFFFFFu };

        const auto result =
            M2VertexParser::parse(data, descriptor);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::OutOfBounds);
    }
}