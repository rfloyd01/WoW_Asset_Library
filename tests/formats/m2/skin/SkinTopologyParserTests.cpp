#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <vector>

#include "wow/core/Error.h"
#include "wow/formats/m2/skin/SkinTopology.h"

namespace wow::formats::m2::skin
{
    namespace
    {
        struct TopologyFixture
        {
            std::vector<std::byte> data;
            SkinHeader header;
        };

        void appendUint16(
            std::vector<std::byte>& data,
            std::uint16_t value)
        {
            data.push_back(
                static_cast<std::byte>(
                    value & 0xFFu));

            data.push_back(
                static_cast<std::byte>(
                    (value >> 8) & 0xFFu));
        }

        TopologyFixture makeTopology(
            std::initializer_list<std::uint16_t> lookup,
            std::initializer_list<std::uint16_t> indices)
        {
            TopologyFixture fixture;

            fixture.data.resize(SkinHeaderSize);

            fixture.header.magic = SkinHeaderMagic;

            fixture.header.vertexLookup = {
                static_cast<std::uint32_t>(lookup.size()),
                static_cast<std::uint32_t>(
                    fixture.data.size())
            };

            for (const auto value : lookup)
            {
                appendUint16(fixture.data, value);
            }

            fixture.header.triangleIndices = {
                static_cast<std::uint32_t>(indices.size()),
                static_cast<std::uint32_t>(
                    fixture.data.size())
            };

            for (const auto value : indices)
            {
                appendUint16(fixture.data, value);
            }

            return fixture;
        }

        std::vector<std::uint16_t> toVector(
            std::span<const std::uint16_t> values)
        {
            return {
                values.begin(),
                values.end()
            };
        }
    }

    TEST(SkinTopologyParserTests, ParsesEmptyTopology)
    {
        const auto fixture = makeTopology({}, {});

        const auto result = SkinTopologyParser::parse(
            fixture.data, fixture.header);

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value().vertexLookupCount(), 0u);
        EXPECT_EQ(result.value().triangleIndexCount(), 0u);
        EXPECT_EQ(result.value().triangleCount(), 0u);
    }

    TEST(SkinTopologyParserTests, ParsesVertexLookup)
    {
        const auto fixture =
            makeTopology({ 7, 4, 9 }, { 0, 1, 2 });

        const auto result = SkinTopologyParser::parse(
            fixture.data, fixture.header);

        ASSERT_TRUE(result);

        EXPECT_EQ(
            toVector(result.value().vertexLookup()),
            (std::vector<std::uint16_t>{7, 4, 9}));
    }

    TEST(SkinTopologyParserTests, ParsesTriangleIndices)
    {
        const auto fixture =
            makeTopology({ 7, 4, 9 }, { 2, 0, 1 });

        const auto result = SkinTopologyParser::parse(
            fixture.data, fixture.header);

        ASSERT_TRUE(result);

        EXPECT_EQ(
            toVector(result.value().triangleIndices()),
            (std::vector<std::uint16_t>{2, 0, 1}));
    }

    TEST(SkinTopologyParserTests, CalculatesTriangleCount)
    {
        const auto fixture = makeTopology(
            { 0, 1, 2, 3 },
            { 0, 1, 2, 2, 3, 0 });

        const auto result = SkinTopologyParser::parse(
            fixture.data, fixture.header);

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value().vertexLookupCount(), 4u);
        EXPECT_EQ(result.value().triangleIndexCount(), 6u);
        EXPECT_EQ(result.value().triangleCount(), 2u);
    }

    TEST(SkinTopologyParserTests, AcceptsLookupWithoutTriangles)
    {
        const auto fixture =
            makeTopology({ 7, 4, 9 }, {});

        const auto result = SkinTopologyParser::parse(
            fixture.data, fixture.header);

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value().vertexLookupCount(), 3u);
        EXPECT_EQ(result.value().triangleCount(), 0u);
    }

    TEST(SkinTopologyParserTests, PreservesMaximumLookupValue)
    {
        const auto fixture =
            makeTopology({ 65535, 256, 32768 }, { 0, 1, 2 });

        const auto result = SkinTopologyParser::parse(
            fixture.data, fixture.header);

        ASSERT_TRUE(result);

        EXPECT_EQ(
            toVector(result.value().vertexLookup()),
            (std::vector<std::uint16_t>{
            65535, 256, 32768
        }));
    }

    TEST(SkinTopologyParserTests, ReadsLittleEndianValues)
    {
        auto fixture = makeTopology({ 0 }, { 0, 0, 0 });

        const auto offset =
            fixture.header.vertexLookup.offset;

        fixture.data[offset] = std::byte{ 0x34 };
        fixture.data[offset + 1] = std::byte{ 0x12 };

        const auto result = SkinTopologyParser::parse(
            fixture.data, fixture.header);

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value().vertexLookup()[0],
            0x1234u);
    }

    TEST(SkinTopologyParserTests, OwnsDecodedData)
    {
        const auto result = []()
            {
                const auto fixture =
                    makeTopology({ 7, 4, 9 }, { 0, 1, 2 });

                return SkinTopologyParser::parse(
                    fixture.data, fixture.header);
            }();

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value().vertexLookup()[0],
            7u);

        EXPECT_EQ(result.value().triangleCount(), 1u);
    }

    TEST(SkinTopologyParserTests, ResolvesIdentityLookup)
    {
        const auto fixture =
            makeTopology({ 0, 1, 2 }, { 2, 0, 1 });

        const auto result = SkinTopologyParser::parse(
            fixture.data, fixture.header);

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value().resolveTriangleIndices(),
            (std::vector<std::uint16_t>{2, 0, 1}));
    }

    TEST(SkinTopologyParserTests, ResolvesNonIdentityLookup)
    {
        const auto fixture =
            makeTopology({ 7, 4, 9 }, { 2, 0, 1 });

        const auto result = SkinTopologyParser::parse(
            fixture.data, fixture.header);

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value().resolveTriangleIndices(),
            (std::vector<std::uint16_t>{9, 7, 4}));
    }

    TEST(SkinTopologyParserTests, ResolvesMultipleTriangles)
    {
        const auto fixture = makeTopology(
            { 7, 4, 9, 12 },
            { 0, 1, 2, 2, 3, 0 });

        const auto result = SkinTopologyParser::parse(
            fixture.data, fixture.header);

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value().resolveTriangleIndices(),
            (std::vector<std::uint16_t>{
            7, 4, 9, 9, 12, 7
        }));
    }

    TEST(SkinTopologyParserTests, PreservesDuplicateLookupEntries)
    {
        const auto fixture =
            makeTopology({ 7, 7, 9 }, { 0, 1, 2 });

        const auto result = SkinTopologyParser::parse(
            fixture.data, fixture.header);

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value().resolveTriangleIndices(),
            (std::vector<std::uint16_t>{7, 7, 9}));
    }

    TEST(SkinTopologyParserTests, PreservesDegenerateTriangles)
    {
        const auto fixture =
            makeTopology({ 7, 4, 9 }, { 0, 0, 0 });

        const auto result = SkinTopologyParser::parse(
            fixture.data, fixture.header);

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value().resolveTriangleIndices(),
            (std::vector<std::uint16_t>{7, 7, 7}));
    }

    TEST(SkinTopologyParserTests, ResolutionPreservesRawIndices)
    {
        const auto fixture =
            makeTopology({ 7, 4, 9 }, { 2, 0, 1 });

        const auto result = SkinTopologyParser::parse(
            fixture.data, fixture.header);

        ASSERT_TRUE(result);

        const auto resolved =
            result.value().resolveTriangleIndices();

        EXPECT_EQ(
            resolved,
            (std::vector<std::uint16_t>{9, 7, 4}));

        EXPECT_EQ(
            toVector(result.value().triangleIndices()),
            (std::vector<std::uint16_t>{2, 0, 1}));
    }

    TEST(SkinTopologyParserTests, ResolvesEmptyTopology)
    {
        const auto fixture = makeTopology({}, {});

        const auto result = SkinTopologyParser::parse(
            fixture.data, fixture.header);

        ASSERT_TRUE(result);

        EXPECT_TRUE(
            result.value().resolveTriangleIndices().empty());
    }

    TEST(SkinTopologyParserTests, RejectsIncompleteTriangle)
    {
        const auto fixture =
            makeTopology({ 0, 1, 2 }, { 0, 1 });

        const auto result = SkinTopologyParser::parse(
            fixture.data, fixture.header);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidData);
    }

    TEST(SkinTopologyParserTests, RejectsTrailingIndex)
    {
        const auto fixture =
            makeTopology({ 0, 1, 2 }, { 0, 1, 2, 0 });

        const auto result = SkinTopologyParser::parse(
            fixture.data, fixture.header);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidData);
    }

    TEST(SkinTopologyParserTests, RejectsIndexEqualToLookupCount)
    {
        const auto fixture =
            makeTopology({ 7, 4, 9 }, { 0, 1, 3 });

        const auto result = SkinTopologyParser::parse(
            fixture.data, fixture.header);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidData);

        ASSERT_TRUE(result.error().offset);

        EXPECT_EQ(
            result.error().offset.value(),
            fixture.header.triangleIndices.offset + 4u);
    }

    TEST(SkinTopologyParserTests, RejectsMaximumTriangleIndex)
    {
        const auto fixture =
            makeTopology({ 7, 4, 9 }, { 0, 1, 65535 });

        const auto result = SkinTopologyParser::parse(
            fixture.data, fixture.header);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidData);
    }

    TEST(SkinTopologyParserTests, RejectsTrianglesWithoutLookup)
    {
        const auto fixture =
            makeTopology({}, { 0, 0, 0 });

        const auto result = SkinTopologyParser::parse(
            fixture.data, fixture.header);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidData);
    }

    TEST(SkinTopologyParserTests, RejectsInvalidLaterTriangle)
    {
        const auto fixture = makeTopology(
            { 0, 1, 2 },
            { 0, 1, 2, 0, 1, 3 });

        const auto result = SkinTopologyParser::parse(
            fixture.data, fixture.header);

        ASSERT_FALSE(result);

        ASSERT_TRUE(result.error().offset);

        EXPECT_EQ(
            result.error().offset.value(),
            fixture.header.triangleIndices.offset + 10u);
    }

    TEST(SkinTopologyParserTests, RejectsTruncatedVertexLookup)
    {
        auto fixture = makeTopology({ 0, 1, 2 }, {});

        fixture.data.pop_back();

        const auto result = SkinTopologyParser::parse(
            fixture.data, fixture.header);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::OutOfBounds);
    }

    TEST(SkinTopologyParserTests, RejectsTruncatedTriangleIndices)
    {
        auto fixture =
            makeTopology({ 0, 1, 2 }, { 0, 1, 2 });

        fixture.data.pop_back();

        const auto result = SkinTopologyParser::parse(
            fixture.data, fixture.header);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::OutOfBounds);
    }

    TEST(SkinTopologyParserTests, RejectsInvalidLookupOffset)
    {
        auto fixture =
            makeTopology({ 0, 1, 2 }, { 0, 1, 2 });

        fixture.header.vertexLookup.offset = 0xFFFFFFFFu;

        const auto result = SkinTopologyParser::parse(
            fixture.data, fixture.header);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::OutOfBounds);
    }

    TEST(SkinTopologyParserTests, RejectsInvalidTriangleOffset)
    {
        auto fixture =
            makeTopology({ 0, 1, 2 }, { 0, 1, 2 });

        fixture.header.triangleIndices.offset = 0xFFFFFFFFu;

        const auto result = SkinTopologyParser::parse(
            fixture.data, fixture.header);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::OutOfBounds);
    }

    TEST(SkinTopologyParserTests, RejectsLookupOverlappingHeader)
    {
        auto fixture =
            makeTopology({ 0, 1, 2 }, { 0, 1, 2 });

        fixture.header.vertexLookup.offset = 4;

        const auto result = SkinTopologyParser::parse(
            fixture.data, fixture.header);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidData);
    }

    TEST(SkinTopologyParserTests, RejectsIndicesOverlappingHeader)
    {
        auto fixture =
            makeTopology({ 0, 1, 2 }, { 0, 1, 2 });

        fixture.header.triangleIndices.offset = 12;

        const auto result = SkinTopologyParser::parse(
            fixture.data, fixture.header);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidData);
    }

    TEST(SkinTopologyParserTests, AcceptsValidM2References)
    {
        const auto fixture =
            makeTopology({ 7, 4, 9 }, { 0, 1, 2 });

        const auto result = SkinTopologyParser::parse(
            fixture.data, fixture.header);

        ASSERT_TRUE(result);

        EXPECT_TRUE(
            result.value().validateM2VertexReferences(10));
    }

    TEST(SkinTopologyParserTests, RejectsReferenceEqualToM2Count)
    {
        const auto fixture =
            makeTopology({ 7, 4, 9 }, { 0, 1, 2 });

        const auto result = SkinTopologyParser::parse(
            fixture.data, fixture.header);

        ASSERT_TRUE(result);

        const auto validation =
            result.value().validateM2VertexReferences(9);

        ASSERT_FALSE(validation);

        EXPECT_EQ(
            validation.error().code,
            core::ErrorCode::InvalidData);
    }

    TEST(SkinTopologyParserTests, RejectsUnusedInvalidM2Reference)
    {
        const auto fixture =
            makeTopology({ 0, 1, 2, 999 }, { 0, 1, 2 });

        const auto result = SkinTopologyParser::parse(
            fixture.data, fixture.header);

        ASSERT_TRUE(result);

        EXPECT_FALSE(
            result.value().validateM2VertexReferences(3));
    }

    TEST(SkinTopologyParserTests, AcceptsEmptyM2AndEmptyTopology)
    {
        const auto fixture = makeTopology({}, {});

        const auto result = SkinTopologyParser::parse(
            fixture.data, fixture.header);

        ASSERT_TRUE(result);

        EXPECT_TRUE(
            result.value().validateM2VertexReferences(0));
    }

    TEST(SkinTopologyParserTests, RejectsReferencesIntoEmptyM2)
    {
        const auto fixture =
            makeTopology({ 0 }, { 0, 0, 0 });

        const auto result = SkinTopologyParser::parse(
            fixture.data, fixture.header);

        ASSERT_TRUE(result);

        EXPECT_FALSE(
            result.value().validateM2VertexReferences(0));
    }

    TEST(SkinTopologyParserTests, AcceptsFullUint16VertexRange)
    {
        const auto fixture =
            makeTopology({ 65535 }, { 0, 0, 0 });

        const auto result = SkinTopologyParser::parse(
            fixture.data, fixture.header);

        ASSERT_TRUE(result);

        EXPECT_TRUE(
            result.value().validateM2VertexReferences(65536));

        EXPECT_FALSE(
            result.value().validateM2VertexReferences(65535));
    }
}
