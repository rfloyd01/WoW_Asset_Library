#include <gtest/gtest.h>

#include <bit>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <vector>

#include "wow/core/Error.h"
#include "wow/formats/m2/skin/SkinHeader.h"
#include "wow/formats/m2/skin/SkinSubmesh.h"

namespace wow::formats::m2::skin
{
    namespace
    {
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

        std::vector<std::byte> makeRecord(
            std::uint16_t id = 101)
        {
            std::vector<std::byte> data;

            appendUint16(data, id);
            appendUint16(data, 2);
            appendUint16(data, 10);
            appendUint16(data, 20);
            appendUint16(data, 30);
            appendUint16(data, 60);
            appendUint16(data, 4);
            appendUint16(data, 8);
            appendUint16(data, 3);
            appendUint16(data, 7);

            // Center position
            appendFloat(data, 1.25f);
            appendFloat(data, -2.5f);
            appendFloat(data, 3.75f);

            // Sort center position
            appendFloat(data, -4.0f);
            appendFloat(data, 5.5f);
            appendFloat(data, 6.25f);

            // Sort radius
            appendFloat(data, 12.5f);

            return data;
        }
    }

    TEST(SkinSubmeshParserTests, ReadsCompleteRecord)
    {
        const auto data = makeRecord();

        ASSERT_EQ(data.size(), SkinSubmeshRecordSize);

        io::BinaryReader reader{ data };

        const auto result =
            SkinSubmeshParser::read(reader);

        ASSERT_TRUE(result);

        EXPECT_EQ(reader.position(), 48u);
    }

    TEST(SkinSubmeshParserTests, ReadsIdentifierAndLevel)
    {
        const auto data = makeRecord();

        io::BinaryReader reader{ data };

        const auto result =
            SkinSubmeshParser::read(reader);

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value().submeshId, 101u);
        EXPECT_EQ(result.value().level, 2u);
    }

    TEST(SkinSubmeshParserTests, ReadsVertexRange)
    {
        const auto data = makeRecord();

        io::BinaryReader reader{ data };

        const auto result =
            SkinSubmeshParser::read(reader);

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value().vertexStart, 10u);
        EXPECT_EQ(result.value().vertexCount, 20u);
    }

    TEST(SkinSubmeshParserTests, ReadsTriangleRange)
    {
        const auto data = makeRecord();

        io::BinaryReader reader{ data };

        const auto result =
            SkinSubmeshParser::read(reader);

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value().triangleStart, 30u);
        EXPECT_EQ(result.value().triangleCount, 60u);
    }

    TEST(SkinSubmeshParserTests, ReadsBoneFields)
    {
        const auto data = makeRecord();

        io::BinaryReader reader{ data };

        const auto result =
            SkinSubmeshParser::read(reader);

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value().boneCount, 4u);
        EXPECT_EQ(result.value().boneStart, 8u);
        EXPECT_EQ(result.value().boneInfluences, 3u);
        EXPECT_EQ(result.value().centerBoneIndex, 7u);
    }

    TEST(SkinSubmeshParserTests, ReadsCenterPosition)
    {
        const auto data = makeRecord();

        io::BinaryReader reader{ data };

        const auto result =
            SkinSubmeshParser::read(reader);

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value().centerPosition,
            (math::Vector3{ 1.25f, -2.5f, 3.75f }));
    }

    TEST(SkinSubmeshParserTests, ReadsSortCenterPosition)
    {
        const auto data = makeRecord();

        io::BinaryReader reader{ data };

        const auto result =
            SkinSubmeshParser::read(reader);

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value().sortCenterPosition,
            (math::Vector3{ -4.0f, 5.5f, 6.25f }));
    }

    TEST(SkinSubmeshParserTests, ReadsSortRadius)
    {
        const auto data = makeRecord();

        io::BinaryReader reader{ data };

        const auto result =
            SkinSubmeshParser::read(reader);

        ASSERT_TRUE(result);

        EXPECT_FLOAT_EQ(
            result.value().sortRadius, 12.5f);
    }

    TEST(SkinSubmeshParserTests, ReadsZeroInitializedRecord)
    {
        const std::vector<std::byte> data(
            SkinSubmeshRecordSize);

        io::BinaryReader reader{ data };

        const auto result =
            SkinSubmeshParser::read(reader);

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value(), SkinSubmesh{});
    }

    TEST(SkinSubmeshParserTests, PreservesMaximumUint16Fields)
    {
        std::vector<std::byte> data(
            SkinSubmeshRecordSize);

        for (std::size_t i = 0; i < 20; ++i)
        {
            data[i] = std::byte{ 0xFF };
        }

        io::BinaryReader reader{ data };

        const auto result =
            SkinSubmeshParser::read(reader);

        ASSERT_TRUE(result);

        constexpr auto maximum =
            std::numeric_limits<std::uint16_t>::max();

        const auto& submesh = result.value();

        EXPECT_EQ(submesh.submeshId, maximum);
        EXPECT_EQ(submesh.level, maximum);
        EXPECT_EQ(submesh.vertexStart, maximum);
        EXPECT_EQ(submesh.vertexCount, maximum);
        EXPECT_EQ(submesh.triangleStart, maximum);
        EXPECT_EQ(submesh.triangleCount, maximum);
        EXPECT_EQ(submesh.boneCount, maximum);
        EXPECT_EQ(submesh.boneStart, maximum);
        EXPECT_EQ(submesh.boneInfluences, maximum);
        EXPECT_EQ(submesh.centerBoneIndex, maximum);
    }

    TEST(SkinSubmeshParserTests, ReadsFromNonzeroPosition)
    {
        std::vector<std::byte> data(16);

        const auto record = makeRecord();

        data.insert(
            data.end(),
            record.begin(),
            record.end());

        io::BinaryReader reader{ data };

        ASSERT_TRUE(reader.seek(16));

        const auto result =
            SkinSubmeshParser::read(reader);

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value().submeshId, 101u);
        EXPECT_EQ(reader.position(), 64u);
    }

    TEST(SkinSubmeshParserTests, ReadsConsecutiveRecords)
    {
        auto data = makeRecord(100);

        const auto second = makeRecord(200);

        data.insert(
            data.end(),
            second.begin(),
            second.end());

        io::BinaryReader reader{ data };

        const auto firstResult =
            SkinSubmeshParser::read(reader);

        const auto secondResult =
            SkinSubmeshParser::read(reader);

        ASSERT_TRUE(firstResult);
        ASSERT_TRUE(secondResult);

        EXPECT_EQ(firstResult.value().submeshId, 100u);
        EXPECT_EQ(secondResult.value().submeshId, 200u);

        EXPECT_EQ(reader.position(), 96u);
        EXPECT_TRUE(reader.eof());
    }

    TEST(SkinSubmeshParserTests, LeavesTrailingBytesUnread)
    {
        auto data = makeRecord();

        data.resize(64);

        io::BinaryReader reader{ data };

        ASSERT_TRUE(
            SkinSubmeshParser::read(reader));

        EXPECT_EQ(reader.position(), 48u);
        EXPECT_EQ(reader.remaining(), 16u);
    }

    TEST(SkinSubmeshParserTests, RejectsEveryTruncatedRecord)
    {
        const auto record = makeRecord();

        for (std::size_t size = 0;
            size < SkinSubmeshRecordSize;
            ++size)
        {
            SCOPED_TRACE(size);

            const std::span<const std::byte> data{
                record.data(), size
            };

            io::BinaryReader reader{ data };

            const auto result =
                SkinSubmeshParser::read(reader);

            ASSERT_FALSE(result);

            EXPECT_EQ(
                result.error().code,
                core::ErrorCode::OutOfBounds);

            EXPECT_EQ(reader.position(), 0u);
        }
    }

    TEST(SkinSubmeshParserTests, FailedReadPreservesPosition)
    {
        const std::vector<std::byte> data(60);

        io::BinaryReader reader{ data };

        ASSERT_TRUE(reader.seek(20));

        const auto result =
            SkinSubmeshParser::read(reader);

        ASSERT_FALSE(result);

        EXPECT_EQ(reader.position(), 20u);

        ASSERT_TRUE(result.error().offset.has_value());

        EXPECT_EQ(*result.error().offset, 20u);
    }

    TEST(SkinSubmeshParserTests, ParsesEmptyArray)
    {
        const auto result =
            SkinSubmeshParser::parse(
                {}, io::ArrayDescriptor{ 0, 0 });

        ASSERT_TRUE(result);

        EXPECT_TRUE(result.value().empty());
    }

    TEST(SkinSubmeshParserTests, EmptyArrayIgnoresOffset)
    {
        const auto result =
            SkinSubmeshParser::parse(
                {},
                io::ArrayDescriptor{
                    0,
                    std::numeric_limits<
                        std::uint32_t>::max()
                });

        ASSERT_TRUE(result);

        EXPECT_TRUE(result.value().empty());
    }

    TEST(SkinSubmeshParserTests, ParsesSingleSubmesh)
    {
        const auto data = makeRecord();

        const auto result =
            SkinSubmeshParser::parse(
                data, io::ArrayDescriptor{ 1, 0 });

        ASSERT_TRUE(result);

        ASSERT_EQ(result.value().size(), 1u);

        EXPECT_EQ(result.value()[0].submeshId, 101u);
    }

    TEST(SkinSubmeshParserTests, ParsesArrayAtNonzeroOffset)
    {
        std::vector<std::byte> data(64);

        const auto record = makeRecord();

        data.insert(
            data.end(),
            record.begin(),
            record.end());

        const auto result =
            SkinSubmeshParser::parse(
                data, io::ArrayDescriptor{ 1, 64 });

        ASSERT_TRUE(result);

        ASSERT_EQ(result.value().size(), 1u);

        EXPECT_EQ(result.value()[0].submeshId, 101u);
    }

    TEST(SkinSubmeshParserTests, ParsesMultipleSubmeshes)
    {
        auto data = makeRecord(100);

        const auto second = makeRecord(200);
        const auto third = makeRecord(300);

        data.insert(
            data.end(),
            second.begin(),
            second.end());

        data.insert(
            data.end(),
            third.begin(),
            third.end());

        const auto result =
            SkinSubmeshParser::parse(
                data, io::ArrayDescriptor{ 3, 0 });

        ASSERT_TRUE(result);

        ASSERT_EQ(result.value().size(), 3u);

        EXPECT_EQ(result.value()[0].submeshId, 100u);
        EXPECT_EQ(result.value()[1].submeshId, 200u);
        EXPECT_EQ(result.value()[2].submeshId, 300u);
    }

    TEST(SkinSubmeshParserTests, PreservesDuplicateIdentifiers)
    {
        auto data = makeRecord(101);

        const auto second = makeRecord(101);

        data.insert(
            data.end(),
            second.begin(),
            second.end());

        const auto result =
            SkinSubmeshParser::parse(
                data, io::ArrayDescriptor{ 2, 0 });

        ASSERT_TRUE(result);

        ASSERT_EQ(result.value().size(), 2u);

        EXPECT_EQ(
            result.value()[0].submeshId,
            result.value()[1].submeshId);
    }

    TEST(SkinSubmeshParserTests, IgnoresTrailingArrayData)
    {
        auto data = makeRecord();

        data.resize(96);

        const auto result =
            SkinSubmeshParser::parse(
                data, io::ArrayDescriptor{ 1, 0 });

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value().size(), 1u);
    }

    TEST(SkinSubmeshParserTests, OwnsDecodedData)
    {
        const auto result = []()
            {
                const auto data = makeRecord();

                return SkinSubmeshParser::parse(
                    data, io::ArrayDescriptor{ 1, 0 });
            }();

        ASSERT_TRUE(result);

        ASSERT_EQ(result.value().size(), 1u);

        EXPECT_EQ(result.value()[0].submeshId, 101u);

        EXPECT_FLOAT_EQ(
            result.value()[0].sortRadius, 12.5f);
    }

    TEST(SkinSubmeshParserTests, RejectsTruncatedArray)
    {
        const auto data = makeRecord();

        const auto result =
            SkinSubmeshParser::parse(
                data, io::ArrayDescriptor{ 2, 0 });

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::OutOfBounds);
    }

    TEST(SkinSubmeshParserTests, RejectsInvalidOffset)
    {
        const auto data = makeRecord();

        const auto result =
            SkinSubmeshParser::parse(
                data, io::ArrayDescriptor{ 1, 100 });

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::OutOfBounds);
    }

    TEST(SkinSubmeshParserTests, RejectsNonemptyArrayAtEnd)
    {
        const auto data = makeRecord();

        const auto result =
            SkinSubmeshParser::parse(
                data, io::ArrayDescriptor{ 1, 48 });

        EXPECT_FALSE(result);
    }

    TEST(SkinSubmeshParserTests, RejectsMaximumOffset)
    {
        const auto data = makeRecord();

        const auto result =
            SkinSubmeshParser::parse(
                data,
                io::ArrayDescriptor{
                    1,
                    std::numeric_limits<
                        std::uint32_t>::max()
                });

        EXPECT_FALSE(result);
    }

    TEST(SkinSubmeshParserTests, RejectsExcessiveCount)
    {
        const auto data = makeRecord();

        const auto result =
            SkinSubmeshParser::parse(
                data,
                io::ArrayDescriptor{
                    std::numeric_limits<
                        std::uint32_t>::max(),
                    0
                });

        EXPECT_FALSE(result);
    }

    TEST(SkinSubmeshParserTests, DecodesDesolaceRockSubmesh)
    {
        std::vector<std::byte> data;

        appendUint16(data, 0);   // Submesh ID
        appendUint16(data, 0);   // Level
        appendUint16(data, 0);   // Vertex start
        appendUint16(data, 191); // Vertex count
        appendUint16(data, 0);   // Triangle start
        appendUint16(data, 948); // Triangle count
        appendUint16(data, 1);   // Bone count
        appendUint16(data, 0);   // Bone start
        appendUint16(data, 0);   // Bone influences
        appendUint16(data, 0);   // Center bone index

        appendFloat(data, 0.18185201287269592f);
        appendFloat(data, 0.254728227853775f);
        appendFloat(data, 4.699728012084961f);

        appendFloat(data, 0.18185201287269592f);
        appendFloat(data, 0.254728227853775f);
        appendFloat(data, 4.699728012084961f);

        appendFloat(data, 11.148496627807617f);

        ASSERT_EQ(data.size(), SkinSubmeshRecordSize);

        const auto result =
            SkinSubmeshParser::parse(
                data, io::ArrayDescriptor{ 1, 0 });

        ASSERT_TRUE(result);

        ASSERT_EQ(result.value().size(), 1u);

        const auto& submesh = result.value()[0];

        EXPECT_EQ(submesh.submeshId, 0u);
        EXPECT_EQ(submesh.level, 0u);

        EXPECT_EQ(submesh.vertexStart, 0u);
        EXPECT_EQ(submesh.vertexCount, 191u);

        EXPECT_EQ(submesh.triangleStart, 0u);
        EXPECT_EQ(submesh.triangleCount, 948u);

        EXPECT_EQ(submesh.boneCount, 1u);
        EXPECT_EQ(submesh.boneStart, 0u);
        EXPECT_EQ(submesh.boneInfluences, 0u);
        EXPECT_EQ(submesh.centerBoneIndex, 0u);

        EXPECT_EQ(
            submesh.centerPosition,
            (math::Vector3{
                0.18185201287269592f,
                0.254728227853775f,
                4.699728012084961f
                }));

        EXPECT_EQ(
            submesh.sortCenterPosition,
            submesh.centerPosition);

        EXPECT_FLOAT_EQ(
            submesh.sortRadius,
            11.148496627807617f);
    }
}
