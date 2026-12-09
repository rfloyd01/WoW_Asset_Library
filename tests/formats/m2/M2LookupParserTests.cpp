#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <limits>
#include <vector>

#include "wow/core/Error.h"
#include "wow/formats/m2/M2LookupParser.h"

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

        std::vector<std::byte> makeLookup(
            std::initializer_list<std::uint16_t> entries)
        {
            std::vector<std::byte> data;

            for (const auto entry : entries)
            {
                appendUint16(data, entry);
            }

            return data;
        }
    }

    TEST(M2LookupParserTests, ParsesEmptyArray)
    {
        const auto result =
            M2LookupParser::parse(
                {}, io::ArrayDescriptor{ 0, 0 });

        ASSERT_TRUE(result);

        EXPECT_TRUE(result.value().empty());
    }

    TEST(M2LookupParserTests, EmptyArrayIgnoresOffset)
    {
        const auto result =
            M2LookupParser::parse(
                {}, io::ArrayDescriptor{ 0, 0xFFFFFFFFu });

        ASSERT_TRUE(result);

        EXPECT_TRUE(result.value().empty());
    }

    TEST(M2LookupParserTests, ParsesSingleEntry)
    {
        const auto data = makeLookup({ 42 });

        const auto result =
            M2LookupParser::parse(
                data, io::ArrayDescriptor{ 1, 0 });

        ASSERT_TRUE(result);

        ASSERT_EQ(result.value().size(), 1u);

        EXPECT_EQ(result.value()[0], 42u);
    }

    TEST(M2LookupParserTests, ParsesMultipleEntries)
    {
        const auto data =
            makeLookup({ 0, 1, 2, 3, 4 });

        const auto result =
            M2LookupParser::parse(
                data, io::ArrayDescriptor{ 5, 0 });

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value(),
            (std::vector<std::uint16_t>{
            0, 1, 2, 3, 4
        }));
    }

    TEST(M2LookupParserTests, DecodesLittleEndianValues)
    {
        const std::vector<std::byte> data{
            std::byte{0x34},
            std::byte{0x12},
            std::byte{0xCD},
            std::byte{0xAB}
        };

        const auto result =
            M2LookupParser::parse(
                data, io::ArrayDescriptor{ 2, 0 });

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value(),
            (std::vector<std::uint16_t>{
            0x1234, 0xABCD
        }));
    }

    TEST(M2LookupParserTests, ParsesArrayAtNonzeroOffset)
    {
        std::vector<std::byte> data(
            64, std::byte{ 0xCC });

        const auto lookup =
            makeLookup({ 3, 7, 12 });

        data.insert(
            data.end(),
            lookup.begin(),
            lookup.end());

        const auto result =
            M2LookupParser::parse(
                data, io::ArrayDescriptor{ 3, 64 });

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value(),
            (std::vector<std::uint16_t>{
            3, 7, 12
        }));
    }

    TEST(M2LookupParserTests, IgnoresTrailingData)
    {
        auto data = makeLookup({ 1, 2, 3 });

        data.resize(32, std::byte{ 0xCC });

        const auto result =
            M2LookupParser::parse(
                data, io::ArrayDescriptor{ 3, 0 });

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value(),
            (std::vector<std::uint16_t>{
            1, 2, 3
        }));
    }

    TEST(M2LookupParserTests, OwnsDecodedData)
    {
        const auto result = []()
            {
                const auto data =
                    makeLookup({ 5, 10, 15 });

                return M2LookupParser::parse(
                    data, io::ArrayDescriptor{ 3, 0 });
            }();

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value(),
            (std::vector<std::uint16_t>{
            5, 10, 15
        }));
    }

    TEST(M2LookupParserTests, PreservesNonSequentialEntries)
    {
        const auto data =
            makeLookup({ 2, 4, 0, 3, 1 });

        const auto result =
            M2LookupParser::parse(
                data, io::ArrayDescriptor{ 5, 0 });

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value(),
            (std::vector<std::uint16_t>{
            2, 4, 0, 3, 1
        }));
    }

    TEST(M2LookupParserTests, PreservesDuplicateEntries)
    {
        const auto data =
            makeLookup({ 2, 4, 2, 4, 2 });

        const auto result =
            M2LookupParser::parse(
                data, io::ArrayDescriptor{ 5, 0 });

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value(),
            (std::vector<std::uint16_t>{
            2, 4, 2, 4, 2
        }));
    }

    TEST(M2LookupParserTests, PreservesZeroEntries)
    {
        const auto data =
            makeLookup({ 0, 0, 0 });

        const auto result =
            M2LookupParser::parse(
                data, io::ArrayDescriptor{ 3, 0 });

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value(),
            (std::vector<std::uint16_t>{
            0, 0, 0
        }));
    }

    TEST(M2LookupParserTests, PreservesSentinelValues)
    {
        const auto data =
            makeLookup({ 0, 0xFFFF, 2, 0xFFFF });

        const auto result =
            M2LookupParser::parse(
                data, io::ArrayDescriptor{ 4, 0 });

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value(),
            (std::vector<std::uint16_t>{
            0, 65535, 2, 65535
        }));
    }

    TEST(M2LookupParserTests, PreservesHighBitValues)
    {
        const auto data =
            makeLookup({
                0x7FFF,
                0x8000,
                0x8001,
                0xFFFE,
                0xFFFF
                });

        const auto result =
            M2LookupParser::parse(
                data, io::ArrayDescriptor{ 5, 0 });

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value(),
            (std::vector<std::uint16_t>{
            32767,
                32768,
                32769,
                65534,
                65535
        }));
    }

    TEST(M2LookupParserTests, PreservesEveryPossibleValue)
    {
        std::vector<std::byte> data;

        constexpr std::uint32_t valueCount = 65536;

        data.reserve(
            valueCount * M2LookupRecordSize);

        for (std::uint32_t i = 0;
            i < valueCount;
            ++i)
        {
            appendUint16(
                data,
                static_cast<std::uint16_t>(i));
        }

        const auto result =
            M2LookupParser::parse(
                data, io::ArrayDescriptor{ valueCount, 0 });

        ASSERT_TRUE(result);

        ASSERT_EQ(
            result.value().size(),
            valueCount);

        for (std::uint32_t i = 0;
            i < valueCount;
            ++i)
        {
            ASSERT_EQ(result.value()[i], i);
        }
    }

    TEST(M2LookupParserTests, RejectsTruncatedArray)
    {
        const auto data = makeLookup({ 1, 2 });

        const auto result =
            M2LookupParser::parse(
                data, io::ArrayDescriptor{ 3, 0 });

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::OutOfBounds);
    }

    TEST(M2LookupParserTests, RejectsPartialFinalEntry)
    {
        auto data = makeLookup({ 1, 2 });

        data.push_back(std::byte{ 0x03 });

        const auto result =
            M2LookupParser::parse(
                data, io::ArrayDescriptor{ 3, 0 });

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::OutOfBounds);
    }

    TEST(M2LookupParserTests, RejectsInvalidOffset)
    {
        const auto data = makeLookup({ 1 });

        const auto result =
            M2LookupParser::parse(
                data, io::ArrayDescriptor{ 1, 100 });

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::OutOfBounds);
    }

    TEST(M2LookupParserTests, RejectsNonemptyArrayAtEnd)
    {
        const auto data = makeLookup({ 1, 2 });

        const auto result =
            M2LookupParser::parse(
                data, io::ArrayDescriptor{ 1, 4 });

        EXPECT_FALSE(result);
    }

    TEST(M2LookupParserTests, RejectsMaximumOffset)
    {
        const auto data = makeLookup({ 1 });

        const auto result =
            M2LookupParser::parse(
                data, io::ArrayDescriptor{ 1, 0xFFFFFFFFu });

        EXPECT_FALSE(result);
    }

    TEST(M2LookupParserTests, RejectsExcessiveCount)
    {
        const auto data = makeLookup({ 1 });

        const auto result =
            M2LookupParser::parse(
                data,
                io::ArrayDescriptor{
                    std::numeric_limits<
                        std::uint32_t>::max(),
                    0
                });

        EXPECT_FALSE(result);
    }

    TEST(M2LookupParserTests, DecodesDesolaceRockLookups)
    {
        constexpr std::uint32_t textureOffset = 9856;
        constexpr std::uint32_t weightOffset = 9872;
        constexpr std::uint32_t transformOffset = 9888;

        std::vector<std::byte> modelData(
            transformOffset + M2LookupRecordSize,
            std::byte{ 0xCC });

        // Texture lookup: [0]
        modelData[textureOffset] =
            std::byte{ 0x00 };

        modelData[textureOffset + 1] =
            std::byte{ 0x00 };

        // Texture weight lookup: [0]
        modelData[weightOffset] =
            std::byte{ 0x00 };

        modelData[weightOffset + 1] =
            std::byte{ 0x00 };

        // Texture transform lookup: [65535]
        modelData[transformOffset] =
            std::byte{ 0xFF };

        modelData[transformOffset + 1] =
            std::byte{ 0xFF };

        const auto textureResult =
            M2LookupParser::parse(
                modelData,
                io::ArrayDescriptor{ 1, textureOffset });

        const auto coordinateResult =
            M2LookupParser::parse(
                modelData,
                io::ArrayDescriptor{ 0, 0 });

        const auto weightResult =
            M2LookupParser::parse(
                modelData,
                io::ArrayDescriptor{ 1, weightOffset });

        const auto transformResult =
            M2LookupParser::parse(
                modelData,
                io::ArrayDescriptor{ 1, transformOffset });

        ASSERT_TRUE(textureResult);
        ASSERT_TRUE(coordinateResult);
        ASSERT_TRUE(weightResult);
        ASSERT_TRUE(transformResult);

        EXPECT_EQ(
            textureResult.value(),
            (std::vector<std::uint16_t>{0}));

        EXPECT_TRUE(
            coordinateResult.value().empty());

        EXPECT_EQ(
            weightResult.value(),
            (std::vector<std::uint16_t>{0}));

        EXPECT_EQ(
            transformResult.value(),
            (std::vector<std::uint16_t>{65535}));
    }
}