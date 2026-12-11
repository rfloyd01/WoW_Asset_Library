#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <vector>

#include "wow/core/Error.h"
#include "wow/formats/m2/skin/SkinHeader.h"

namespace wow::formats::m2::skin
{
    namespace
    {
        void writeUint32(
            std::vector<std::byte>& data,
            std::size_t offset,
            std::uint32_t value)
        {
            for (unsigned int i = 0; i < 4; ++i)
            {
                data.at(offset + i) =
                    static_cast<std::byte>(
                        (value >> (i * 8)) & 0xFFu);
            }
        }

        void writeArray(
            std::vector<std::byte>& data,
            std::size_t offset,
            std::uint32_t count,
            std::uint32_t arrayOffset)
        {
            writeUint32(data, offset, count);

            writeUint32(
                data,
                offset + 4,
                arrayOffset);
        }

        std::vector<std::byte> makeHeader()
        {
            std::vector<std::byte> data(56);

            // Native bytes: S K I N
            writeUint32(data, 0, 0x4E494B53u);

            return data;
        }

        std::vector<std::byte> makeRockSizedSkin()
        {
            auto data = makeHeader();

            data.resize(3216);

            writeArray(data, 4, 191, 64);
            writeArray(data, 12, 948, 448);
            writeArray(data, 20, 191, 2352);
            writeArray(data, 28, 1, 3120);
            writeArray(data, 36, 1, 3168);

            writeUint32(data, 44, 0);

            writeArray(data, 48, 1, 3200);

            return data;
        }
    }

    TEST(SkinHeaderParserTests, ParsesMinimalHeader)
    {
        const auto data = makeHeader();

        const auto result =
            SkinHeaderParser::parse(data);

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value().magic,
            SkinHeaderMagic);

        EXPECT_EQ(
            result.value().headerSize(),
            56u);
    }

    TEST(SkinHeaderParserTests, ParsesEmptyArrays)
    {
        const auto data = makeHeader();

        const auto result =
            SkinHeaderParser::parse(data);

        ASSERT_TRUE(result);

        const auto& header = result.value();

        EXPECT_TRUE(header.vertexLookup.empty());
        EXPECT_TRUE(header.triangleIndices.empty());
        EXPECT_TRUE(header.boneIndices.empty());
        EXPECT_TRUE(header.submeshes.empty());
        EXPECT_TRUE(header.textureUnits.empty());
        EXPECT_TRUE(header.shadowBatches.empty());
    }

    TEST(SkinHeaderParserTests, PreservesBoneCount)
    {
        auto data = makeHeader();

        writeUint32(data, 44, 64);

        const auto result =
            SkinHeaderParser::parse(data);

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value().boneCount, 64u);
    }

    TEST(SkinHeaderParserTests, ReadsEveryArrayDescriptor)
    {
        auto data = makeHeader();

        writeArray(data, 4, 0, 100);
        writeArray(data, 12, 0, 200);
        writeArray(data, 20, 0, 300);
        writeArray(data, 28, 0, 400);
        writeArray(data, 36, 0, 500);
        writeArray(data, 48, 0, 600);

        const auto result =
            SkinHeaderParser::parse(data);

        ASSERT_TRUE(result);

        const auto& header = result.value();

        EXPECT_EQ(
            header.vertexLookup,
            (io::ArrayDescriptor{ 0, 100 }));

        EXPECT_EQ(
            header.triangleIndices,
            (io::ArrayDescriptor{ 0, 200 }));

        EXPECT_EQ(
            header.boneIndices,
            (io::ArrayDescriptor{ 0, 300 }));

        EXPECT_EQ(
            header.submeshes,
            (io::ArrayDescriptor{ 0, 400 }));

        EXPECT_EQ(
            header.textureUnits,
            (io::ArrayDescriptor{ 0, 500 }));

        EXPECT_EQ(
            header.shadowBatches,
            (io::ArrayDescriptor{ 0, 600 }));
    }

    TEST(SkinHeaderParserTests, ParsesRockSizedSkin)
    {
        const auto data = makeRockSizedSkin();

        const auto result =
            SkinHeaderParser::parse(data);

        ASSERT_TRUE(result);

        const auto& header = result.value();

        EXPECT_EQ(
            header.vertexLookup,
            (io::ArrayDescriptor{ 191, 64 }));

        EXPECT_EQ(
            header.triangleIndices,
            (io::ArrayDescriptor{ 948, 448 }));

        EXPECT_EQ(
            header.boneIndices,
            (io::ArrayDescriptor{ 191, 2352 }));

        EXPECT_EQ(
            header.submeshes,
            (io::ArrayDescriptor{ 1, 3120 }));

        EXPECT_EQ(
            header.textureUnits,
            (io::ArrayDescriptor{ 1, 3168 }));

        EXPECT_EQ(header.boneCount, 0u);

        EXPECT_EQ(
            header.shadowBatches,
            (io::ArrayDescriptor{ 1, 3200 }));
    }

    TEST(SkinHeaderParserTests, AcceptsArrayImmediatelyAfterHeader)
    {
        auto data = makeHeader();

        data.resize(58);

        writeArray(data, 4, 1, 56);

        const auto result =
            SkinHeaderParser::parse(data);

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value().vertexLookup,
            (io::ArrayDescriptor{ 1, 56 }));
    }

    TEST(SkinHeaderParserTests, AcceptsPaddingBeforeArray)
    {
        auto data = makeHeader();

        data.resize(130);

        writeArray(data, 4, 1, 128);

        const auto result =
            SkinHeaderParser::parse(data);

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value().vertexLookup.offset,
            128u);
    }

    TEST(SkinHeaderParserTests, AcceptsTrailingData)
    {
        auto data = makeRockSizedSkin();

        data.resize(4096);

        EXPECT_TRUE(SkinHeaderParser::parse(data));
    }

    TEST(SkinHeaderParserTests, EmptyArrayIgnoresInvalidOffset)
    {
        auto data = makeHeader();

        writeArray(data, 4, 0, 0xFFFFFFFFu);

        const auto result =
            SkinHeaderParser::parse(data);

        ASSERT_TRUE(result);

        EXPECT_TRUE(
            result.value().vertexLookup.empty());
    }

    TEST(SkinHeaderParserTests, RejectsEmptyInput)
    {
        const std::vector<std::byte> data;

        const auto result =
            SkinHeaderParser::parse(data);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::OutOfBounds);
    }

    TEST(SkinHeaderParserTests, RejectsTruncatedMagic)
    {
        for (std::size_t size = 1; size < 4; ++size)
        {
            SCOPED_TRACE(size);

            auto data = makeHeader();

            data.resize(size);

            const auto result =
                SkinHeaderParser::parse(data);

            ASSERT_FALSE(result);

            EXPECT_EQ(
                result.error().code,
                core::ErrorCode::OutOfBounds);
        }
    }

    TEST(SkinHeaderParserTests, RejectsInvalidMagic)
    {
        auto data = makeHeader();

        writeUint32(data, 0, 0);

        const auto result =
            SkinHeaderParser::parse(data);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidMagic);

        ASSERT_TRUE(result.error().offset);

        EXPECT_EQ(result.error().offset.value(), 0u);
    }

    TEST(SkinHeaderParserTests, RejectsReversedMagic)
    {
        auto data = makeHeader();

        // Native bytes: N I K S
        writeUint32(data, 0, 0x534B494Eu);

        const auto result =
            SkinHeaderParser::parse(data);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidMagic);
    }

    TEST(SkinHeaderParserTests, RejectsTruncatedHeader)
    {
        for (std::size_t size = 4; size < 56; ++size)
        {
            SCOPED_TRACE(size);

            auto data = makeHeader();

            data.resize(size);

            const auto result =
                SkinHeaderParser::parse(data);

            ASSERT_FALSE(result);

            EXPECT_EQ(
                result.error().code,
                core::ErrorCode::OutOfBounds);

            ASSERT_TRUE(result.error().offset);

            EXPECT_EQ(
                result.error().offset.value(),
                size);
        }
    }

    TEST(SkinHeaderParserTests, RejectsArrayOverlappingHeader)
    {
        auto data = makeHeader();

        data.resize(128);

        writeArray(data, 4, 1, 54);

        const auto result =
            SkinHeaderParser::parse(data);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidData);

        ASSERT_TRUE(result.error().offset);

        EXPECT_EQ(result.error().offset.value(), 54u);
    }

    TEST(SkinHeaderParserTests, RejectsTruncatedVertexLookup)
    {
        auto data = makeHeader();

        data.resize(59);

        writeArray(data, 4, 2, 56);

        const auto result =
            SkinHeaderParser::parse(data);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::OutOfBounds);
    }

    TEST(SkinHeaderParserTests, RejectsTruncatedTriangleIndices)
    {
        auto data = makeHeader();

        data.resize(61);

        writeArray(data, 12, 3, 56);

        const auto result =
            SkinHeaderParser::parse(data);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::OutOfBounds);
    }

    TEST(SkinHeaderParserTests, RejectsTruncatedBoneIndices)
    {
        auto data = makeHeader();

        data.resize(59);

        writeArray(data, 20, 1, 56);

        const auto result =
            SkinHeaderParser::parse(data);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::OutOfBounds);
    }

    TEST(SkinHeaderParserTests, RejectsTruncatedSubmesh)
    {
        auto data = makeHeader();

        data.resize(103);

        writeArray(data, 28, 1, 56);

        const auto result =
            SkinHeaderParser::parse(data);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::OutOfBounds);
    }

    TEST(SkinHeaderParserTests, RejectsTruncatedTextureUnit)
    {
        auto data = makeHeader();

        data.resize(79);

        writeArray(data, 36, 1, 56);

        const auto result =
            SkinHeaderParser::parse(data);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::OutOfBounds);
    }

    TEST(SkinHeaderParserTests, RejectsInvalidShadowBatchOffset)
    {
        auto data = makeHeader();

        writeArray(data, 48, 1, 1000);

        const auto result =
            SkinHeaderParser::parse(data);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::OutOfBounds);
    }

    TEST(SkinHeaderParserTests, RejectsExcessiveArrayCount)
    {
        auto data = makeHeader();

        writeArray(
            data,
            4,
            std::numeric_limits<std::uint32_t>::max(),
            56);

        const auto result =
            SkinHeaderParser::parse(data);

        ASSERT_FALSE(result);

        EXPECT_TRUE(
            result.error().code ==
            core::ErrorCode::OutOfBounds ||
            result.error().code ==
            core::ErrorCode::InvalidData);
    }

    TEST(SkinHeaderParserTests, RejectsMaximumArrayOffset)
    {
        auto data = makeHeader();

        writeArray(data, 4, 1, 0xFFFFFFFFu);

        const auto result =
            SkinHeaderParser::parse(data);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::OutOfBounds);
    }

    TEST(SkinHeaderParserTests, RejectsNonemptyArrayAtEndOfFile)
    {
        auto data = makeHeader();

        writeArray(data, 4, 1, 56);

        const auto result =
            SkinHeaderParser::parse(data);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::OutOfBounds);
    }

    TEST(SkinHeaderParserTests, DefersTriangleCountValidation)
    {
        auto data = makeHeader();

        data.resize(64);

        // Four indices cannot form complete triangles.
        writeArray(data, 12, 4, 56);

        const auto result =
            SkinHeaderParser::parse(data);

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value().triangleIndices.count,
            4u);
    }

    TEST(SkinHeaderParserTests, DefersBoneIndexCountValidation)
    {
        auto data = makeHeader();

        data.resize(68);

        writeArray(data, 4, 2, 56);
        writeArray(data, 20, 1, 64);

        const auto result =
            SkinHeaderParser::parse(data);

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value().vertexLookup.count,
            2u);

        EXPECT_EQ(
            result.value().boneIndices.count,
            1u);
    }

    TEST(SkinHeaderParserTests, HeaderOwnsDecodedData)
    {
        const auto result = []()
            {
                const auto data = makeRockSizedSkin();

                return SkinHeaderParser::parse(data);
            }();

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value().vertexLookup.count,
            191u);

        EXPECT_EQ(
            result.value().triangleIndices.count,
            948u);
    }
}
