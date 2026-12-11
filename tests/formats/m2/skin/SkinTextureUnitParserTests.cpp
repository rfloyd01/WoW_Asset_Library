#include <gtest/gtest.h>

#include <bit>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <vector>

#include "wow/core/Error.h"
#include "wow/formats/m2/skin/SkinHeader.h"
#include "wow/formats/m2/skin/SkinTextureUnit.h"

namespace wow::formats::m2::skin
{
    namespace
    {
        void appendUint8(
            std::vector<std::byte>& data,
            std::uint8_t value)
        {
            data.push_back(
                static_cast<std::byte>(value));
        }

        void appendInt8(
            std::vector<std::byte>& data,
            std::int8_t value)
        {
            appendUint8(
                data,
                std::bit_cast<std::uint8_t>(value));
        }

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

        std::vector<std::byte> makeRecord(
            std::uint16_t sectionIndex = 3,
            std::uint16_t materialIndex = 5)
        {
            std::vector<std::byte> data;

            appendUint8(data, 0x12);
            appendInt8(data, -7);

            appendUint16(data, 0x8123);
            appendUint16(data, sectionIndex);
            appendUint16(data, 0x3456);
            appendUint16(data, 0xFFFF);
            appendUint16(data, materialIndex);
            appendUint16(data, 2);
            appendUint16(data, 3);
            appendUint16(data, 11);
            appendUint16(data, 12);
            appendUint16(data, 13);
            appendUint16(data, 14);

            return data;
        }
    }

    TEST(SkinTextureUnitParserTests, ReadsCompleteRecord)
    {
        const auto data = makeRecord();

        ASSERT_EQ(data.size(), SkinTextureUnitRecordSize);

        io::BinaryReader reader{ data };

        const auto result =
            SkinTextureUnitParser::read(reader);

        ASSERT_TRUE(result);

        EXPECT_EQ(reader.position(), 24u);
        EXPECT_TRUE(reader.eof());
    }

    TEST(SkinTextureUnitParserTests, ReadsFlagsAndPriority)
    {
        const auto data = makeRecord();

        io::BinaryReader reader{ data };

        const auto result =
            SkinTextureUnitParser::read(reader);

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value().flags, 0x12u);
        EXPECT_EQ(result.value().priority, -7);
    }

    TEST(SkinTextureUnitParserTests, PreservesShaderIdHighBit)
    {
        const auto data = makeRecord();

        io::BinaryReader reader{ data };

        const auto result =
            SkinTextureUnitParser::read(reader);

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value().shaderId, 0x8123u);
    }

    TEST(SkinTextureUnitParserTests, ReadsSectionIndexAndFlags2)
    {
        const auto data = makeRecord();

        io::BinaryReader reader{ data };

        const auto result =
            SkinTextureUnitParser::read(reader);

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value().skinSectionIndex, 3u);
        EXPECT_EQ(result.value().flags2, 0x3456u);
    }

    TEST(SkinTextureUnitParserTests, PreservesColorSentinel)
    {
        const auto data = makeRecord();

        io::BinaryReader reader{ data };

        const auto result =
            SkinTextureUnitParser::read(reader);

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value().colorIndex, 0xFFFFu);
    }

    TEST(SkinTextureUnitParserTests, ReadsMaterialFields)
    {
        const auto data = makeRecord();

        io::BinaryReader reader{ data };

        const auto result =
            SkinTextureUnitParser::read(reader);

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value().materialIndex, 5u);
        EXPECT_EQ(result.value().materialLayer, 2u);
    }

    TEST(SkinTextureUnitParserTests, ReadsMultipleTextureCount)
    {
        const auto data = makeRecord();

        io::BinaryReader reader{ data };

        const auto result =
            SkinTextureUnitParser::read(reader);

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value().textureCount, 3u);
    }

    TEST(SkinTextureUnitParserTests, ReadsAllComboIndices)
    {
        const auto data = makeRecord();

        io::BinaryReader reader{ data };

        const auto result =
            SkinTextureUnitParser::read(reader);

        ASSERT_TRUE(result);

        const auto& unit = result.value();

        EXPECT_EQ(unit.textureComboIndex, 11u);
        EXPECT_EQ(unit.textureCoordComboIndex, 12u);
        EXPECT_EQ(unit.textureWeightComboIndex, 13u);
        EXPECT_EQ(unit.textureTransformComboIndex, 14u);
    }

    TEST(SkinTextureUnitParserTests, ReadsZeroInitializedRecord)
    {
        const std::vector<std::byte> data(
            SkinTextureUnitRecordSize);

        io::BinaryReader reader{ data };

        const auto result =
            SkinTextureUnitParser::read(reader);

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value(), SkinTextureUnit{});
    }

    TEST(SkinTextureUnitParserTests, PreservesMaximumUnsignedFields)
    {
        const std::vector<std::byte> data(
            SkinTextureUnitRecordSize,
            std::byte{ 0xFF });

        io::BinaryReader reader{ data };

        const auto result =
            SkinTextureUnitParser::read(reader);

        ASSERT_TRUE(result);

        const auto& unit = result.value();

        EXPECT_EQ(unit.flags, 255u);
        EXPECT_EQ(unit.priority, -1);

        EXPECT_EQ(unit.shaderId, 65535u);
        EXPECT_EQ(unit.skinSectionIndex, 65535u);
        EXPECT_EQ(unit.flags2, 65535u);
        EXPECT_EQ(unit.colorIndex, 65535u);
        EXPECT_EQ(unit.materialIndex, 65535u);
        EXPECT_EQ(unit.materialLayer, 65535u);
        EXPECT_EQ(unit.textureCount, 65535u);
        EXPECT_EQ(unit.textureComboIndex, 65535u);
        EXPECT_EQ(unit.textureCoordComboIndex, 65535u);
        EXPECT_EQ(unit.textureWeightComboIndex, 65535u);
        EXPECT_EQ(unit.textureTransformComboIndex, 65535u);
    }

    TEST(SkinTextureUnitParserTests, ReadsMinimumSignedPriority)
    {
        auto data = makeRecord();

        data[1] = std::byte{ 0x80 };

        io::BinaryReader reader{ data };

        const auto result =
            SkinTextureUnitParser::read(reader);

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value().priority,
            std::numeric_limits<std::int8_t>::min());
    }

    TEST(SkinTextureUnitParserTests, ReadsMaximumSignedPriority)
    {
        auto data = makeRecord();

        data[1] = std::byte{ 0x7F };

        io::BinaryReader reader{ data };

        const auto result =
            SkinTextureUnitParser::read(reader);

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value().priority,
            std::numeric_limits<std::int8_t>::max());
    }

    TEST(SkinTextureUnitParserTests, ReadsFromNonzeroPosition)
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
            SkinTextureUnitParser::read(reader);

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value().skinSectionIndex, 3u);
        EXPECT_EQ(reader.position(), 40u);
    }

    TEST(SkinTextureUnitParserTests, ReadsConsecutiveRecords)
    {
        auto data = makeRecord(3, 5);

        const auto second = makeRecord(4, 6);

        data.insert(
            data.end(),
            second.begin(),
            second.end());

        io::BinaryReader reader{ data };

        const auto firstResult =
            SkinTextureUnitParser::read(reader);

        const auto secondResult =
            SkinTextureUnitParser::read(reader);

        ASSERT_TRUE(firstResult);
        ASSERT_TRUE(secondResult);

        EXPECT_EQ(
            firstResult.value().skinSectionIndex, 3u);

        EXPECT_EQ(
            secondResult.value().skinSectionIndex, 4u);

        EXPECT_EQ(
            secondResult.value().materialIndex, 6u);

        EXPECT_EQ(reader.position(), 48u);
        EXPECT_TRUE(reader.eof());
    }

    TEST(SkinTextureUnitParserTests, LeavesTrailingBytesUnread)
    {
        auto data = makeRecord();

        data.resize(40);

        io::BinaryReader reader{ data };

        ASSERT_TRUE(
            SkinTextureUnitParser::read(reader));

        EXPECT_EQ(reader.position(), 24u);
        EXPECT_EQ(reader.remaining(), 16u);
    }

    TEST(SkinTextureUnitParserTests, RejectsEveryTruncatedRecord)
    {
        const auto record = makeRecord();

        for (std::size_t size = 0;
            size < SkinTextureUnitRecordSize;
            ++size)
        {
            SCOPED_TRACE(size);

            const std::span<const std::byte> data{
                record.data(), size
            };

            io::BinaryReader reader{ data };

            const auto result =
                SkinTextureUnitParser::read(reader);

            ASSERT_FALSE(result);

            EXPECT_EQ(
                result.error().code,
                core::ErrorCode::OutOfBounds);

            EXPECT_EQ(reader.position(), 0u);
        }
    }

    TEST(SkinTextureUnitParserTests, FailedReadPreservesPosition)
    {
        const std::vector<std::byte> data(32);

        io::BinaryReader reader{ data };

        ASSERT_TRUE(reader.seek(16));

        const auto result =
            SkinTextureUnitParser::read(reader);

        ASSERT_FALSE(result);

        EXPECT_EQ(reader.position(), 16u);

        ASSERT_TRUE(result.error().offset.has_value());

        EXPECT_EQ(*result.error().offset, 16u);
    }

    TEST(SkinTextureUnitParserTests, ParsesEmptyArray)
    {
        const auto result =
            SkinTextureUnitParser::parse(
                {}, io::ArrayDescriptor{ 0, 0 });

        ASSERT_TRUE(result);

        EXPECT_TRUE(result.value().empty());
    }

    TEST(SkinTextureUnitParserTests, EmptyArrayIgnoresOffset)
    {
        const auto result =
            SkinTextureUnitParser::parse(
                {},
                io::ArrayDescriptor{
                    0,
                    std::numeric_limits<
                        std::uint32_t>::max()
                });

        ASSERT_TRUE(result);

        EXPECT_TRUE(result.value().empty());
    }

    TEST(SkinTextureUnitParserTests, ParsesSingleTextureUnit)
    {
        const auto data = makeRecord();

        const auto result =
            SkinTextureUnitParser::parse(
                data, io::ArrayDescriptor{ 1, 0 });

        ASSERT_TRUE(result);

        ASSERT_EQ(result.value().size(), 1u);

        EXPECT_EQ(result.value()[0].materialIndex, 5u);
    }

    TEST(SkinTextureUnitParserTests, ParsesArrayAtNonzeroOffset)
    {
        std::vector<std::byte> data(64);

        const auto record = makeRecord();

        data.insert(
            data.end(),
            record.begin(),
            record.end());

        const auto result =
            SkinTextureUnitParser::parse(
                data, io::ArrayDescriptor{ 1, 64 });

        ASSERT_TRUE(result);

        ASSERT_EQ(result.value().size(), 1u);

        EXPECT_EQ(
            result.value()[0].skinSectionIndex, 3u);
    }

    TEST(SkinTextureUnitParserTests, ParsesMultipleTextureUnits)
    {
        auto data = makeRecord(0, 10);

        const auto second = makeRecord(1, 20);
        const auto third = makeRecord(2, 30);

        data.insert(
            data.end(),
            second.begin(),
            second.end());

        data.insert(
            data.end(),
            third.begin(),
            third.end());

        const auto result =
            SkinTextureUnitParser::parse(
                data, io::ArrayDescriptor{ 3, 0 });

        ASSERT_TRUE(result);

        ASSERT_EQ(result.value().size(), 3u);

        EXPECT_EQ(result.value()[0].materialIndex, 10u);
        EXPECT_EQ(result.value()[1].materialIndex, 20u);
        EXPECT_EQ(result.value()[2].materialIndex, 30u);
    }

    TEST(SkinTextureUnitParserTests, AllowsSharedSubmesh)
    {
        auto data = makeRecord(3, 10);

        const auto second = makeRecord(3, 20);

        data.insert(
            data.end(),
            second.begin(),
            second.end());

        const auto result =
            SkinTextureUnitParser::parse(
                data, io::ArrayDescriptor{ 2, 0 });

        ASSERT_TRUE(result);

        ASSERT_EQ(result.value().size(), 2u);

        EXPECT_EQ(
            result.value()[0].skinSectionIndex,
            result.value()[1].skinSectionIndex);

        EXPECT_NE(
            result.value()[0].materialIndex,
            result.value()[1].materialIndex);
    }

    TEST(SkinTextureUnitParserTests, AllowsSharedMaterial)
    {
        auto data = makeRecord(3, 10);

        const auto second = makeRecord(4, 10);

        data.insert(
            data.end(),
            second.begin(),
            second.end());

        const auto result =
            SkinTextureUnitParser::parse(
                data, io::ArrayDescriptor{ 2, 0 });

        ASSERT_TRUE(result);

        ASSERT_EQ(result.value().size(), 2u);

        EXPECT_NE(
            result.value()[0].skinSectionIndex,
            result.value()[1].skinSectionIndex);

        EXPECT_EQ(
            result.value()[0].materialIndex,
            result.value()[1].materialIndex);
    }

    TEST(SkinTextureUnitParserTests, PreservesDuplicateRecords)
    {
        auto data = makeRecord();

        const auto second = makeRecord();

        data.insert(
            data.end(),
            second.begin(),
            second.end());

        const auto result =
            SkinTextureUnitParser::parse(
                data, io::ArrayDescriptor{ 2, 0 });

        ASSERT_TRUE(result);

        ASSERT_EQ(result.value().size(), 2u);

        EXPECT_EQ(
            result.value()[0],
            result.value()[1]);
    }

    TEST(SkinTextureUnitParserTests, IgnoresTrailingArrayData)
    {
        auto data = makeRecord();

        data.resize(48);

        const auto result =
            SkinTextureUnitParser::parse(
                data, io::ArrayDescriptor{ 1, 0 });

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value().size(), 1u);
    }

    TEST(SkinTextureUnitParserTests, OwnsDecodedData)
    {
        const auto result = []()
            {
                const auto data = makeRecord();

                return SkinTextureUnitParser::parse(
                    data, io::ArrayDescriptor{ 1, 0 });
            }();

        ASSERT_TRUE(result);

        ASSERT_EQ(result.value().size(), 1u);

        EXPECT_EQ(result.value()[0].priority, -7);
        EXPECT_EQ(result.value()[0].shaderId, 0x8123u);
    }

    TEST(SkinTextureUnitParserTests, RejectsTruncatedArray)
    {
        const auto data = makeRecord();

        const auto result =
            SkinTextureUnitParser::parse(
                data, io::ArrayDescriptor{ 2, 0 });

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::OutOfBounds);
    }

    TEST(SkinTextureUnitParserTests, RejectsInvalidOffset)
    {
        const auto data = makeRecord();

        const auto result =
            SkinTextureUnitParser::parse(
                data, io::ArrayDescriptor{ 1, 100 });

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::OutOfBounds);
    }

    TEST(SkinTextureUnitParserTests, RejectsNonemptyArrayAtEnd)
    {
        const auto data = makeRecord();

        const auto result =
            SkinTextureUnitParser::parse(
                data, io::ArrayDescriptor{ 1, 24 });

        EXPECT_FALSE(result);
    }

    TEST(SkinTextureUnitParserTests, RejectsMaximumOffset)
    {
        const auto data = makeRecord();

        const auto result =
            SkinTextureUnitParser::parse(
                data,
                io::ArrayDescriptor{
                    1,
                    std::numeric_limits<
                        std::uint32_t>::max()
                });

        EXPECT_FALSE(result);
    }

    TEST(SkinTextureUnitParserTests, RejectsExcessiveCount)
    {
        const auto data = makeRecord();

        const auto result =
            SkinTextureUnitParser::parse(
                data,
                io::ArrayDescriptor{
                    std::numeric_limits<
                        std::uint32_t>::max(),
                    0
                });

        EXPECT_FALSE(result);
    }

    TEST(SkinTextureUnitParserTests, DecodesDesolaceRockTextureUnit)
    {
        const std::vector<std::byte> data{
            std::byte{0x10}, std::byte{0x00},
            std::byte{0x00}, std::byte{0x00},
            std::byte{0x00}, std::byte{0x00},
            std::byte{0x00}, std::byte{0x00},

            std::byte{0xFF}, std::byte{0xFF},
            std::byte{0x00}, std::byte{0x00},
            std::byte{0x00}, std::byte{0x00},
            std::byte{0x01}, std::byte{0x00},

            std::byte{0x00}, std::byte{0x00},
            std::byte{0x00}, std::byte{0x00},
            std::byte{0x00}, std::byte{0x00},
            std::byte{0x00}, std::byte{0x00}
        };

        ASSERT_EQ(
            data.size(),
            SkinTextureUnitRecordSize);

        const auto result =
            SkinTextureUnitParser::parse(
                data, io::ArrayDescriptor{ 1, 0 });

        ASSERT_TRUE(result);

        ASSERT_EQ(result.value().size(), 1u);

        const auto& unit = result.value()[0];

        EXPECT_EQ(unit.flags, 16u);
        EXPECT_EQ(unit.priority, 0);
        EXPECT_EQ(unit.shaderId, 0u);

        EXPECT_EQ(unit.skinSectionIndex, 0u);
        EXPECT_EQ(unit.flags2, 0u);
        EXPECT_EQ(unit.colorIndex, 65535u);

        EXPECT_EQ(unit.materialIndex, 0u);
        EXPECT_EQ(unit.materialLayer, 0u);

        EXPECT_EQ(unit.textureCount, 1u);

        EXPECT_EQ(unit.textureComboIndex, 0u);
        EXPECT_EQ(unit.textureCoordComboIndex, 0u);
        EXPECT_EQ(unit.textureWeightComboIndex, 0u);
        EXPECT_EQ(unit.textureTransformComboIndex, 0u);
    }
}
