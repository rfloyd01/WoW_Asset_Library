#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <limits>
#include <vector>

#include "wow/core/Error.h"
#include "wow/formats/m2/M2MaterialParser.h"

namespace wow::formats::m2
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

        std::vector<std::byte> makeRecord(
            std::uint16_t flags = 0x1234,
            std::uint16_t blendingMode = 2)
        {
            std::vector<std::byte> data;

            appendUint16(data, flags);
            appendUint16(data, blendingMode);

            return data;
        }
    }

    TEST(M2MaterialParserTests, ReadsCompleteRecord)
    {
        const auto data = makeRecord();

        ASSERT_EQ(data.size(), M2MaterialRecordSize);

        io::BinaryReader reader{ data };

        const auto result =
            M2MaterialParser::read(reader);

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value().flags, 0x1234u);
        EXPECT_EQ(result.value().blendingMode, 2u);

        EXPECT_EQ(reader.position(), 4u);
        EXPECT_TRUE(reader.eof());
    }

    TEST(M2MaterialParserTests, ReadsZeroInitializedRecord)
    {
        const auto data = makeRecord(0, 0);

        io::BinaryReader reader{ data };

        const auto result =
            M2MaterialParser::read(reader);

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value(), M2Material{});
    }

    TEST(M2MaterialParserTests, PreservesMaximumUnsignedValues)
    {
        const auto data = makeRecord(0xFFFF, 0xFFFF);

        io::BinaryReader reader{ data };

        const auto result =
            M2MaterialParser::read(reader);

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value().flags, 65535u);
        EXPECT_EQ(result.value().blendingMode, 65535u);
    }

    TEST(M2MaterialParserTests, PreservesIndividualFlagBits)
    {
        for (unsigned int bit = 0; bit < 16; ++bit)
        {
            SCOPED_TRACE(bit);

            const auto flags =
                static_cast<std::uint16_t>(1u << bit);

            const auto data = makeRecord(flags, 0);

            io::BinaryReader reader{ data };

            const auto result =
                M2MaterialParser::read(reader);

            ASSERT_TRUE(result);

            EXPECT_EQ(result.value().flags, flags);
        }
    }

    TEST(M2MaterialParserTests, PreservesUnknownBlendingMode)
    {
        const auto data = makeRecord(0, 0xABCD);

        io::BinaryReader reader{ data };

        const auto result =
            M2MaterialParser::read(reader);

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value().blendingMode, 0xABCDu);
    }

    TEST(M2MaterialParserTests, DecodesLittleEndianFields)
    {
        const std::vector<std::byte> data{
            std::byte{0x34},
            std::byte{0x12},
            std::byte{0x78},
            std::byte{0x56}
        };

        io::BinaryReader reader{ data };

        const auto result =
            M2MaterialParser::read(reader);

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value().flags, 0x1234u);
        EXPECT_EQ(result.value().blendingMode, 0x5678u);
    }

    TEST(M2MaterialParserTests, ReadsFromNonzeroPosition)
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
            M2MaterialParser::read(reader);

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value().flags, 0x1234u);
        EXPECT_EQ(reader.position(), 20u);
    }

    TEST(M2MaterialParserTests, ReadsConsecutiveRecords)
    {
        auto data = makeRecord(1, 2);

        const auto second = makeRecord(3, 4);

        data.insert(
            data.end(),
            second.begin(),
            second.end());

        io::BinaryReader reader{ data };

        const auto firstResult =
            M2MaterialParser::read(reader);

        const auto secondResult =
            M2MaterialParser::read(reader);

        ASSERT_TRUE(firstResult);
        ASSERT_TRUE(secondResult);

        EXPECT_EQ(
            firstResult.value(),
            (M2Material{ 1, 2 }));

        EXPECT_EQ(
            secondResult.value(),
            (M2Material{ 3, 4 }));

        EXPECT_EQ(reader.position(), 8u);
        EXPECT_TRUE(reader.eof());
    }

    TEST(M2MaterialParserTests, LeavesTrailingBytesUnread)
    {
        auto data = makeRecord();

        data.resize(16);

        io::BinaryReader reader{ data };

        ASSERT_TRUE(M2MaterialParser::read(reader));

        EXPECT_EQ(reader.position(), 4u);
        EXPECT_EQ(reader.remaining(), 12u);
    }

    TEST(M2MaterialParserTests, RejectsEveryTruncatedRecord)
    {
        const auto record = makeRecord();

        for (std::size_t size = 0;
            size < M2MaterialRecordSize;
            ++size)
        {
            SCOPED_TRACE(size);

            const std::span<const std::byte> data{
                record.data(), size
            };

            io::BinaryReader reader{ data };

            const auto result =
                M2MaterialParser::read(reader);

            ASSERT_FALSE(result);

            EXPECT_EQ(
                result.error().code,
                core::ErrorCode::OutOfBounds);

            EXPECT_EQ(reader.position(), 0u);
        }
    }

    TEST(M2MaterialParserTests, FailedReadPreservesPosition)
    {
        const std::vector<std::byte> data(10);

        io::BinaryReader reader{ data };

        ASSERT_TRUE(reader.seek(8));

        const auto result =
            M2MaterialParser::read(reader);

        ASSERT_FALSE(result);

        EXPECT_EQ(reader.position(), 8u);

        ASSERT_TRUE(result.error().offset.has_value());

        EXPECT_EQ(*result.error().offset, 8u);
    }

    TEST(M2MaterialParserTests, ParsesEmptyArray)
    {
        const auto result =
            M2MaterialParser::parse(
                {}, io::ArrayDescriptor{ 0, 0 });

        ASSERT_TRUE(result);

        EXPECT_TRUE(result.value().empty());
    }

    TEST(M2MaterialParserTests, EmptyArrayIgnoresOffset)
    {
        const auto result =
            M2MaterialParser::parse(
                {},
                io::ArrayDescriptor{
                    0,
                    std::numeric_limits<
                        std::uint32_t>::max()
                });

        ASSERT_TRUE(result);

        EXPECT_TRUE(result.value().empty());
    }

    TEST(M2MaterialParserTests, ParsesSingleMaterial)
    {
        const auto data = makeRecord();

        const auto result =
            M2MaterialParser::parse(
                data, io::ArrayDescriptor{ 1, 0 });

        ASSERT_TRUE(result);

        ASSERT_EQ(result.value().size(), 1u);

        EXPECT_EQ(
            result.value()[0],
            (M2Material{ 0x1234, 2 }));
    }

    TEST(M2MaterialParserTests, ParsesArrayAtNonzeroOffset)
    {
        std::vector<std::byte> data(64);

        const auto record = makeRecord();

        data.insert(
            data.end(),
            record.begin(),
            record.end());

        const auto result =
            M2MaterialParser::parse(
                data, io::ArrayDescriptor{ 1, 64 });

        ASSERT_TRUE(result);

        ASSERT_EQ(result.value().size(), 1u);

        EXPECT_EQ(result.value()[0].flags, 0x1234u);
    }

    TEST(M2MaterialParserTests, ParsesMultipleMaterials)
    {
        auto data = makeRecord(1, 0);

        const auto second = makeRecord(2, 1);
        const auto third = makeRecord(4, 2);

        data.insert(
            data.end(),
            second.begin(),
            second.end());

        data.insert(
            data.end(),
            third.begin(),
            third.end());

        const auto result =
            M2MaterialParser::parse(
                data, io::ArrayDescriptor{ 3, 0 });

        ASSERT_TRUE(result);

        ASSERT_EQ(result.value().size(), 3u);

        EXPECT_EQ(
            result.value()[0],
            (M2Material{ 1, 0 }));

        EXPECT_EQ(
            result.value()[1],
            (M2Material{ 2, 1 }));

        EXPECT_EQ(
            result.value()[2],
            (M2Material{ 4, 2 }));
    }

    TEST(M2MaterialParserTests, PreservesDuplicateMaterials)
    {
        auto data = makeRecord();

        const auto second = makeRecord();

        data.insert(
            data.end(),
            second.begin(),
            second.end());

        const auto result =
            M2MaterialParser::parse(
                data, io::ArrayDescriptor{ 2, 0 });

        ASSERT_TRUE(result);

        ASSERT_EQ(result.value().size(), 2u);

        EXPECT_EQ(
            result.value()[0],
            result.value()[1]);
    }

    TEST(M2MaterialParserTests, IgnoresTrailingArrayData)
    {
        auto data = makeRecord();

        data.resize(16);

        const auto result =
            M2MaterialParser::parse(
                data, io::ArrayDescriptor{ 1, 0 });

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value().size(), 1u);
    }

    TEST(M2MaterialParserTests, OwnsDecodedData)
    {
        const auto result = []()
            {
                const auto data = makeRecord();

                return M2MaterialParser::parse(
                    data, io::ArrayDescriptor{ 1, 0 });
            }();

        ASSERT_TRUE(result);

        ASSERT_EQ(result.value().size(), 1u);

        EXPECT_EQ(result.value()[0].flags, 0x1234u);
        EXPECT_EQ(result.value()[0].blendingMode, 2u);
    }

    TEST(M2MaterialParserTests, RejectsTruncatedArray)
    {
        const auto data = makeRecord();

        const auto result =
            M2MaterialParser::parse(
                data, io::ArrayDescriptor{ 2, 0 });

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::OutOfBounds);
    }

    TEST(M2MaterialParserTests, RejectsInvalidOffset)
    {
        const auto data = makeRecord();

        const auto result =
            M2MaterialParser::parse(
                data, io::ArrayDescriptor{ 1, 100 });

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::OutOfBounds);
    }

    TEST(M2MaterialParserTests, RejectsNonemptyArrayAtEnd)
    {
        const auto data = makeRecord();

        const auto result =
            M2MaterialParser::parse(
                data, io::ArrayDescriptor{ 1, 4 });

        EXPECT_FALSE(result);
    }

    TEST(M2MaterialParserTests, RejectsMaximumOffset)
    {
        const auto data = makeRecord();

        const auto result =
            M2MaterialParser::parse(
                data,
                io::ArrayDescriptor{
                    1,
                    std::numeric_limits<
                        std::uint32_t>::max()
                });

        EXPECT_FALSE(result);
    }

    TEST(M2MaterialParserTests, RejectsExcessiveCount)
    {
        const auto data = makeRecord();

        const auto result =
            M2MaterialParser::parse(
                data,
                io::ArrayDescriptor{
                    std::numeric_limits<
                        std::uint32_t>::max(),
                    0
                });

        EXPECT_FALSE(result);
    }

    TEST(M2MaterialParserTests, DecodesDesolaceRockMaterial)
    {
        constexpr std::uint32_t materialOffset = 9824;

        std::vector<std::byte> modelData(
            materialOffset,
            std::byte{ 0xCC });

        modelData.insert(
            modelData.end(),
            {
                std::byte{0x00},
                std::byte{0x00},
                std::byte{0x00},
                std::byte{0x00}
            });

        const auto result =
            M2MaterialParser::parse(
                modelData,
                io::ArrayDescriptor{ 1, materialOffset });

        ASSERT_TRUE(result);

        ASSERT_EQ(result.value().size(), 1u);

        EXPECT_EQ(result.value()[0].flags, 0u);
        EXPECT_EQ(result.value()[0].blendingMode, 0u);
    }
}