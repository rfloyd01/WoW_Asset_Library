#include <gtest/gtest.h>

#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <span>
#include <vector>

#include "wow/core/Error.h"
#include "wow/formats/m2/M2HeaderParser.h"

namespace wow::formats::m2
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

        void writeFloat(
            std::vector<std::byte>& data,
            std::size_t offset,
            float value)
        {
            writeUint32(
                data,
                offset,
                std::bit_cast<std::uint32_t>(value));
        }

        void writeArray(
            std::vector<std::byte>& data,
            std::size_t offset,
            std::uint32_t count,
            std::uint32_t dataOffset)
        {
            writeUint32(data, offset, count);

            writeUint32(
                data,
                offset + 4,
                dataOffset);
        }

        std::vector<std::byte> makeHeader(
            bool extended = false)
        {
            std::vector<std::byte> data(
                extended ? 312 : 304);

            writeUint32(
                data, 0, 0x3032444Du);

            writeUint32(data, 4, 272u);

            if (extended)
            {
                writeUint32(data, 16, 0x08u);
            }

            return data;
        }

        void appendName(
            std::vector<std::byte>& data,
            const char* name)
        {
            const auto offset =
                static_cast<std::uint32_t>(data.size());

            std::uint32_t count = 0;

            do
            {
                data.push_back(
                    static_cast<std::byte>(*name));

                ++count;

            } while (*name++ != '\0');

            writeArray(data, 8, count, offset);
        }
    }

    TEST(M2HeaderParserTests, ParsesBaseHeader)
    {
        const auto data = makeHeader();

        const auto result =
            M2HeaderParser::parse(data);

        ASSERT_TRUE(result);

        const auto& header = result.value();

        EXPECT_EQ(header.magic, io::FourCC{ "MD20" });
        EXPECT_EQ(header.version, 272u);
        EXPECT_EQ(header.headerSize(), 304u);
        EXPECT_EQ(header.globalFlags, 0u);
        EXPECT_FALSE(header.hasTextureCombinerCombos());
        EXPECT_FALSE(header.textureCombinerCombos);
    }

    TEST(M2HeaderParserTests, ParsesExtendedHeader)
    {
        const auto data = makeHeader(true);

        const auto result =
            M2HeaderParser::parse(data);

        ASSERT_TRUE(result);

        const auto& header = result.value();

        EXPECT_EQ(header.headerSize(), 312u);
        EXPECT_TRUE(header.hasTextureCombinerCombos());

        ASSERT_TRUE(header.textureCombinerCombos);

        EXPECT_TRUE(
            header.textureCombinerCombos->empty());
    }

    TEST(M2HeaderParserTests, PreservesGlobalFlags)
    {
        auto data = makeHeader();

        writeUint32(data, 16, 0x80000080u);

        const auto result =
            M2HeaderParser::parse(data);

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value().globalFlags,
            0x80000080u);
    }

    TEST(M2HeaderParserTests, ParsesSkinProfileCount)
    {
        auto data = makeHeader();

        writeUint32(data, 68, 4u);

        const auto result =
            M2HeaderParser::parse(data);

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value().skinProfileCount,
            4u);
    }

    TEST(M2HeaderParserTests, ParsesModelName)
    {
        auto data = makeHeader();

        appendName(data, "DesolaceRock01");

        const auto result =
            M2HeaderParser::parse(data);

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value().name,
            "DesolaceRock01");

        EXPECT_EQ(
            result.value().nameDescriptor,
            (io::ArrayDescriptor{ 15, 304 }));
    }

    TEST(M2HeaderParserTests, AcceptsEmptyModelName)
    {
        const auto data = makeHeader();

        const auto result =
            M2HeaderParser::parse(data);

        ASSERT_TRUE(result);

        EXPECT_TRUE(result.value().name.empty());
    }

    TEST(M2HeaderParserTests, ParsesNullOnlyModelName)
    {
        auto data = makeHeader();

        appendName(data, "");

        const auto result =
            M2HeaderParser::parse(data);

        ASSERT_TRUE(result);

        EXPECT_TRUE(result.value().name.empty());

        EXPECT_EQ(
            result.value().nameDescriptor.count,
            1u);
    }

    TEST(M2HeaderParserTests, ParsesNameAfterExtendedHeader)
    {
        auto data = makeHeader(true);

        appendName(data, "ExtendedModel");

        const auto result =
            M2HeaderParser::parse(data);

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value().name,
            "ExtendedModel");

        EXPECT_EQ(
            result.value().nameDescriptor.offset,
            312u);
    }

    TEST(M2HeaderParserTests, ReadsEveryArrayDescriptor)
    {
        auto data = makeHeader();

        struct DescriptorInfo
        {
            std::size_t offset;
            io::ArrayDescriptor M2Header::* member;
        };

        const std::array descriptors{
            DescriptorInfo{8, &M2Header::nameDescriptor},
            DescriptorInfo{20, &M2Header::globalSequences},
            DescriptorInfo{28, &M2Header::animations},
            DescriptorInfo{36, &M2Header::animationLookup},
            DescriptorInfo{44, &M2Header::bones},
            DescriptorInfo{52, &M2Header::keyBoneLookup},
            DescriptorInfo{60, &M2Header::vertices},
            DescriptorInfo{72, &M2Header::colors},
            DescriptorInfo{80, &M2Header::textures},
            DescriptorInfo{88, &M2Header::textureWeights},
            DescriptorInfo{96, &M2Header::textureTransforms},
            DescriptorInfo{104, &M2Header::replaceableTextureLookup},
            DescriptorInfo{112, &M2Header::materials},
            DescriptorInfo{120, &M2Header::boneLookup},
            DescriptorInfo{128, &M2Header::textureLookup},
            DescriptorInfo{136, &M2Header::textureCoordinateLookup},
            DescriptorInfo{144, &M2Header::textureWeightLookup},
            DescriptorInfo{152, &M2Header::textureTransformLookup},
            DescriptorInfo{216, &M2Header::collisionIndices},
            DescriptorInfo{224, &M2Header::collisionVertices},
            DescriptorInfo{232, &M2Header::collisionNormals},
            DescriptorInfo{240, &M2Header::attachments},
            DescriptorInfo{248, &M2Header::attachmentLookup},
            DescriptorInfo{256, &M2Header::events},
            DescriptorInfo{264, &M2Header::lights},
            DescriptorInfo{272, &M2Header::cameras},
            DescriptorInfo{280, &M2Header::cameraLookup},
            DescriptorInfo{288, &M2Header::ribbonEmitters},
            DescriptorInfo{296, &M2Header::particleEmitters}
        };

        for (const auto& descriptor : descriptors)
        {
            writeArray(
                data,
                descriptor.offset,
                0,
                static_cast<std::uint32_t>(
                    1000 + descriptor.offset));
        }

        const auto result =
            M2HeaderParser::parse(data);

        ASSERT_TRUE(result);

        const auto& header = result.value();

        for (const auto& descriptor : descriptors)
        {
            SCOPED_TRACE(descriptor.offset);

            const auto& array =
                header.*(descriptor.member);

            EXPECT_EQ(array.count, 0u);

            EXPECT_EQ(
                array.offset,
                1000u + descriptor.offset);
        }
    }

    TEST(M2HeaderParserTests, ParsesNonemptyVertexDescriptor)
    {
        auto data = makeHeader();

        data.resize(304 + 2 * 48);

        writeArray(data, 60, 2, 304);

        const auto result =
            M2HeaderParser::parse(data);

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value().vertices,
            (io::ArrayDescriptor{ 2, 304 }));
    }

    TEST(M2HeaderParserTests, ParsesTextureCombinerDescriptor)
    {
        auto data = makeHeader(true);

        data.resize(312 + 6);

        writeArray(data, 304, 3, 312);

        const auto result =
            M2HeaderParser::parse(data);

        ASSERT_TRUE(result);
        ASSERT_TRUE(result.value().textureCombinerCombos);

        EXPECT_EQ(
            result.value().textureCombinerCombos.value(),
            (io::ArrayDescriptor{ 3, 312 }));
    }

    TEST(M2HeaderParserTests, AcceptsMultipleNonemptyArrays)
    {
        auto data = makeHeader();

        data.resize(400);

        writeArray(data, 60, 1, 304);
        writeArray(data, 80, 2, 352);
        writeArray(data, 112, 2, 384);
        writeArray(data, 128, 4, 392);

        const auto result =
            M2HeaderParser::parse(data);

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value().vertices,
            (io::ArrayDescriptor{ 1, 304 }));

        EXPECT_EQ(
            result.value().textures,
            (io::ArrayDescriptor{ 2, 352 }));

        EXPECT_EQ(
            result.value().materials,
            (io::ArrayDescriptor{ 2, 384 }));

        EXPECT_EQ(
            result.value().textureLookup,
            (io::ArrayDescriptor{ 4, 392 }));
    }

    TEST(M2HeaderParserTests, ParsesBoundingBox)
    {
        auto data = makeHeader();

        writeFloat(data, 160, -1.0f);
        writeFloat(data, 164, -2.0f);
        writeFloat(data, 168, -3.0f);

        writeFloat(data, 172, 4.0f);
        writeFloat(data, 176, 5.0f);
        writeFloat(data, 180, 6.0f);

        const auto result =
            M2HeaderParser::parse(data);

        ASSERT_TRUE(result);

        const auto& box =
            result.value().boundingBox;

        EXPECT_EQ(
            box.min,
            (math::Vector3{ -1.0f, -2.0f, -3.0f }));

        EXPECT_EQ(
            box.max,
            (math::Vector3{ 4.0f, 5.0f, 6.0f }));
    }

    TEST(M2HeaderParserTests, ParsesBoundingSphereRadius)
    {
        auto data = makeHeader();

        writeFloat(data, 184, 12.5f);

        const auto result =
            M2HeaderParser::parse(data);

        ASSERT_TRUE(result);

        EXPECT_FLOAT_EQ(
            result.value().boundingSphereRadius,
            12.5f);
    }

    TEST(M2HeaderParserTests, ParsesCollisionBox)
    {
        auto data = makeHeader();

        writeFloat(data, 188, -7.0f);
        writeFloat(data, 192, -8.0f);
        writeFloat(data, 196, -9.0f);

        writeFloat(data, 200, 10.0f);
        writeFloat(data, 204, 11.0f);
        writeFloat(data, 208, 12.0f);

        const auto result =
            M2HeaderParser::parse(data);

        ASSERT_TRUE(result);

        const auto& box =
            result.value().collisionBox;

        EXPECT_EQ(
            box.min,
            (math::Vector3{ -7.0f, -8.0f, -9.0f }));

        EXPECT_EQ(
            box.max,
            (math::Vector3{ 10.0f, 11.0f, 12.0f }));
    }

    TEST(M2HeaderParserTests, ParsesCollisionSphereRadius)
    {
        auto data = makeHeader();

        writeFloat(data, 212, 8.75f);

        const auto result =
            M2HeaderParser::parse(data);

        ASSERT_TRUE(result);

        EXPECT_FLOAT_EQ(
            result.value().collisionSphereRadius,
            8.75f);
    }

    TEST(M2HeaderParserTests, RejectsEmptyInput)
    {
        const auto result =
            M2HeaderParser::parse(
                std::span<const std::byte>{});

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::OutOfBounds);
    }

    TEST(M2HeaderParserTests, RejectsTruncatedPrefix)
    {
        for (std::size_t size = 1; size < 8; ++size)
        {
            SCOPED_TRACE(size);

            const std::vector<std::byte> data(size);

            const auto result =
                M2HeaderParser::parse(data);

            ASSERT_FALSE(result);

            EXPECT_EQ(
                result.error().code,
                core::ErrorCode::OutOfBounds);
        }
    }

    TEST(M2HeaderParserTests, RejectsInvalidMagic)
    {
        auto data = makeHeader();

        writeUint32(data, 0, 0xFFFFFFFFu);

        const auto result =
            M2HeaderParser::parse(data);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidMagic);
    }

    TEST(M2HeaderParserTests, RejectsUnsupportedVersion)
    {
        auto data = makeHeader();

        writeUint32(data, 4, 999u);

        const auto result =
            M2HeaderParser::parse(data);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::UnsupportedVersion);

        ASSERT_TRUE(result.error().offset);

        EXPECT_EQ(result.error().offset.value(), 4u);
    }

    TEST(M2HeaderParserTests, RejectsTruncatedBaseHeader)
    {
        const auto complete = makeHeader();

        for (std::size_t size = 8; size < 304; ++size)
        {
            SCOPED_TRACE(size);

            const auto data =
                std::span<const std::byte>{ complete }
            .first(size);

            const auto result =
                M2HeaderParser::parse(data);

            ASSERT_FALSE(result);

            EXPECT_EQ(
                result.error().code,
                core::ErrorCode::OutOfBounds);
        }
    }

    TEST(M2HeaderParserTests, RejectsTruncatedExtendedHeader)
    {
        const auto complete = makeHeader(true);

        for (std::size_t size = 304; size < 312; ++size)
        {
            SCOPED_TRACE(size);

            const auto data =
                std::span<const std::byte>{ complete }
            .first(size);

            const auto result =
                M2HeaderParser::parse(data);

            ASSERT_FALSE(result);

            EXPECT_EQ(
                result.error().code,
                core::ErrorCode::OutOfBounds);
        }
    }

    TEST(M2HeaderParserTests, RejectsArrayOverlappingHeader)
    {
        auto data = makeHeader();

        writeArray(data, 60, 1, 100);

        const auto result =
            M2HeaderParser::parse(data);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidData);
    }

    TEST(M2HeaderParserTests, RejectsArrayOverlappingExtendedHeader)
    {
        auto data = makeHeader(true);

        data.resize(400);

        writeArray(data, 60, 1, 304);

        const auto result =
            M2HeaderParser::parse(data);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidData);
    }

    TEST(M2HeaderParserTests, RejectsTruncatedVertexArray)
    {
        auto data = makeHeader();

        data.resize(304 + 47);

        writeArray(data, 60, 1, 304);

        const auto result =
            M2HeaderParser::parse(data);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::OutOfBounds);
    }

    TEST(M2HeaderParserTests, RejectsInvalidTextureArrayOffset)
    {
        auto data = makeHeader();

        writeArray(data, 80, 1, 1000);

        const auto result =
            M2HeaderParser::parse(data);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::OutOfBounds);
    }

    TEST(M2HeaderParserTests, RejectsTruncatedMaterialArray)
    {
        auto data = makeHeader();

        data.resize(307);

        writeArray(data, 112, 1, 304);

        const auto result =
            M2HeaderParser::parse(data);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::OutOfBounds);
    }

    TEST(M2HeaderParserTests, RejectsTruncatedCombinerArray)
    {
        auto data = makeHeader(true);

        data.resize(315);

        writeArray(data, 304, 2, 312);

        const auto result =
            M2HeaderParser::parse(data);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::OutOfBounds);
    }

    TEST(M2HeaderParserTests, RejectsUnterminatedModelName)
    {
        auto data = makeHeader();

        appendName(data, "Rock");

        data.back() = std::byte{ 0x41 };

        const auto result =
            M2HeaderParser::parse(data);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidData);
    }

    TEST(M2HeaderParserTests, RejectsTruncatedModelName)
    {
        auto data = makeHeader();

        appendName(data, "Rock");

        data.pop_back();

        const auto result =
            M2HeaderParser::parse(data);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::OutOfBounds);
    }

    TEST(M2HeaderParserTests, RejectsModelNameInsideHeader)
    {
        auto data = makeHeader();

        writeArray(data, 8, 4, 100);

        const auto result =
            M2HeaderParser::parse(data);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidData);
    }

    TEST(M2HeaderParserTests, AcceptsEmptyArrayWithInvalidOffset)
    {
        auto data = makeHeader();

        writeArray(data, 60, 0, 0xFFFFFFFFu);

        const auto result =
            M2HeaderParser::parse(data);

        ASSERT_TRUE(result);

        EXPECT_TRUE(result.value().vertices.empty());

        EXPECT_EQ(
            result.value().vertices.offset,
            0xFFFFFFFFu);
    }

    TEST(M2HeaderParserTests, RejectsExcessiveVertexCount)
    {
        auto data = makeHeader();

        writeArray(
            data,
            60,
            std::numeric_limits<std::uint32_t>::max(),
            304);

        const auto result =
            M2HeaderParser::parse(data);

        ASSERT_FALSE(result);

        // On 32-bit platforms this may overflow size_t.
        // On 64-bit platforms it exceeds the data range.
        EXPECT_TRUE(
            result.error().code ==
            core::ErrorCode::OutOfBounds ||
            result.error().code ==
            core::ErrorCode::InvalidData);
    }
}