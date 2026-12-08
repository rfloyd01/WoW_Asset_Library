#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <span>
#include <vector>

#include "wow/core/Error.h"
#include "wow/formats/m2/M2ContainerParser.h"
#include "wow/io/FourCC.h"

namespace wow::formats::m2
{
    namespace
    {
        using core::ErrorCode;
        using io::FourCC;

        void appendUint32(
            std::vector<std::byte>& data,
            std::uint32_t value)
        {
            for (unsigned int shift = 0;
                shift < 32;
                shift += 8)
            {
                data.push_back(
                    static_cast<std::byte>(
                        (value >> shift) & 0xFFu));
            }
        }

        void appendChunk(
            std::vector<std::byte>& data,
            FourCC id,
            std::span<const std::byte> payload)
        {
            appendUint32(data, id.value());

            appendUint32(
                data,
                static_cast<std::uint32_t>(
                    payload.size()));

            data.insert(
                data.end(),
                payload.begin(),
                payload.end());
        }

        void appendFileIdChunk(
            std::vector<std::byte>& data,
            FourCC id,
            std::initializer_list<std::uint32_t> ids)
        {
            std::vector<std::byte> payload;

            for (const auto fileId : ids)
            {
                appendUint32(payload, fileId);
            }

            appendChunk(data, id, payload);
        }

        std::vector<std::byte> makeModelData(
            std::uint32_t version = 272)
        {
            std::vector<std::byte> data;

            appendUint32(data, FourCC{ "MD20" }.value());
            appendUint32(data, version);

            return data;
        }

        std::vector<std::byte> makeChunkedModel()
        {
            std::vector<std::byte> data;

            const auto model = makeModelData();

            appendChunk(data, FourCC{ "MD21" }, model);

            return data;
        }
    }
    
    TEST(M2ContainerParserTests, ParsesLegacyContainer)
    {
        const auto data = makeModelData();

        const auto result =
            M2ContainerParser::parse(data);

        ASSERT_TRUE(result);

        const auto& container = result.value();

        EXPECT_EQ(
            container.type(),
            M2ContainerType::Legacy);

        EXPECT_EQ(container.modelOffset(), 0u);
        EXPECT_EQ(container.modelSize(), data.size());
        EXPECT_EQ(container.dataSize(), data.size());

        EXPECT_TRUE(container.chunks().empty());

        EXPECT_TRUE(std::ranges::equal(
            container.modelData(), data));
    }

    TEST(M2ContainerParserTests, ParsesChunkedContainer)
    {
        const auto data = makeChunkedModel();

        const auto result =
            M2ContainerParser::parse(data);

        ASSERT_TRUE(result);

        const auto& container = result.value();

        EXPECT_EQ(
            container.type(),
            M2ContainerType::Chunked);

        EXPECT_EQ(container.modelOffset(), 8u);
        EXPECT_EQ(container.modelSize(), 8u);
        EXPECT_EQ(container.dataSize(), 16u);

        ASSERT_EQ(container.chunks().size(), 1u);

        EXPECT_EQ(
            container.chunks()[0].id,
            FourCC{ "MD21" });
    }

    TEST(M2ContainerParserTests, ExposesEmbeddedModelData)
    {
        const auto data = makeChunkedModel();
        const auto expected = makeModelData();

        const auto result =
            M2ContainerParser::parse(data);

        ASSERT_TRUE(result);

        EXPECT_TRUE(std::ranges::equal(
            result.value().modelData(),
            expected));
    }

    TEST(M2ContainerParserTests, PreservesChunkOffsets)
    {
        auto data = makeChunkedModel();

        appendFileIdChunk(
            data, FourCC{ "SFID" }, { 123u });

        const auto result =
            M2ContainerParser::parse(data);

        ASSERT_TRUE(result);

        const auto chunks = result.value().chunks();

        ASSERT_EQ(chunks.size(), 2u);

        EXPECT_EQ(chunks[0].headerOffset, 0u);
        EXPECT_EQ(chunks[0].payloadOffset, 8u);
        EXPECT_EQ(chunks[0].payloadSize, 8u);

        EXPECT_EQ(chunks[1].headerOffset, 16u);
        EXPECT_EQ(chunks[1].payloadOffset, 24u);
        EXPECT_EQ(chunks[1].payloadSize, 4u);
    }

    TEST(M2ContainerParserTests, ExposesChunkPayload)
    {
        auto data = makeChunkedModel();

        appendFileIdChunk(
            data,
            FourCC{ "TXID" },
            { 0x12345678u });

        const auto result =
            M2ContainerParser::parse(data);

        ASSERT_TRUE(result);

        const auto payload =
            result.value().chunkData(1);

        ASSERT_TRUE(payload);
        ASSERT_EQ(payload.value().size(), 4u);

        EXPECT_EQ(payload.value()[0], std::byte{ 0x78 });
        EXPECT_EQ(payload.value()[1], std::byte{ 0x56 });
        EXPECT_EQ(payload.value()[2], std::byte{ 0x34 });
        EXPECT_EQ(payload.value()[3], std::byte{ 0x12 });
    }

    TEST(M2ContainerParserTests, RejectsInvalidChunkIndex)
    {
        const auto data = makeChunkedModel();

        const auto result =
            M2ContainerParser::parse(data);

        ASSERT_TRUE(result);

        const auto payload =
            result.value().chunkData(1);

        ASSERT_FALSE(payload);

        EXPECT_EQ(
            payload.error().code,
            ErrorCode::OutOfBounds);
    }

    TEST(M2ContainerParserTests, ParsesSkinFileIds)
    {
        auto data = makeChunkedModel();

        appendFileIdChunk(
            data,
            FourCC{ "SFID" },
            { 100u, 200u, 300u });

        const auto result =
            M2ContainerParser::parse(data);

        ASSERT_TRUE(result);

        const auto ids = result.value().skinFileIds();

        ASSERT_EQ(ids.size(), 3u);

        EXPECT_EQ(ids[0], 100u);
        EXPECT_EQ(ids[1], 200u);
        EXPECT_EQ(ids[2], 300u);
    }

    TEST(M2ContainerParserTests, ParsesTextureFileIds)
    {
        auto data = makeChunkedModel();

        appendFileIdChunk(
            data,
            FourCC{ "TXID" },
            { 400u, 500u });

        const auto result =
            M2ContainerParser::parse(data);

        ASSERT_TRUE(result);

        const auto ids = result.value().textureFileIds();

        ASSERT_EQ(ids.size(), 2u);

        EXPECT_EQ(ids[0], 400u);
        EXPECT_EQ(ids[1], 500u);
    }

    TEST(M2ContainerParserTests, PreservesZeroFileIds)
    {
        auto data = makeChunkedModel();

        appendFileIdChunk(
            data,
            FourCC{ "TXID" },
            { 100u, 0u, 200u });

        const auto result =
            M2ContainerParser::parse(data);

        ASSERT_TRUE(result);

        const auto ids = result.value().textureFileIds();

        ASSERT_EQ(ids.size(), 3u);

        EXPECT_EQ(ids[0], 100u);
        EXPECT_EQ(ids[1], 0u);
        EXPECT_EQ(ids[2], 200u);
    }

    TEST(M2ContainerParserTests, PreservesDuplicateFileIds)
    {
        auto data = makeChunkedModel();

        appendFileIdChunk(
            data,
            FourCC{ "TXID" },
            { 100u, 100u, 200u });

        const auto result =
            M2ContainerParser::parse(data);

        ASSERT_TRUE(result);

        const auto ids = result.value().textureFileIds();

        ASSERT_EQ(ids.size(), 3u);

        EXPECT_EQ(ids[0], 100u);
        EXPECT_EQ(ids[1], 100u);
        EXPECT_EQ(ids[2], 200u);
    }

    TEST(M2ContainerParserTests, ParsesBoneFileIds)
    {
        auto data = makeChunkedModel();

        appendFileIdChunk(
            data,
            FourCC{ "BFID" },
            { 600u, 700u });

        const auto result =
            M2ContainerParser::parse(data);

        ASSERT_TRUE(result);

        const auto ids = result.value().boneFileIds();

        ASSERT_EQ(ids.size(), 2u);

        EXPECT_EQ(ids[0], 600u);
        EXPECT_EQ(ids[1], 700u);
    }

    TEST(M2ContainerParserTests, ParsesSkeletonFileId)
    {
        auto data = makeChunkedModel();

        appendFileIdChunk(
            data, FourCC{ "SKID" }, { 800u });

        const auto result =
            M2ContainerParser::parse(data);

        ASSERT_TRUE(result);

        const auto id = result.value().skeletonFileId();

        ASSERT_TRUE(id.has_value());
        EXPECT_EQ(id.value(), 800u);
    }

    TEST(M2ContainerParserTests, PreservesZeroSkeletonId)
    {
        auto data = makeChunkedModel();

        appendFileIdChunk(
            data, FourCC{ "SKID" }, { 0u });

        const auto result =
            M2ContainerParser::parse(data);

        ASSERT_TRUE(result);

        const auto id = result.value().skeletonFileId();

        ASSERT_TRUE(id.has_value());
        EXPECT_EQ(id.value(), 0u);
    }

    TEST(M2ContainerParserTests, ParsesAnimationReferences)
    {
        auto data = makeChunkedModel();

        const std::array<std::byte, 16> payload{
            std::byte{0x01}, std::byte{0x00},
            std::byte{0x02}, std::byte{0x00},
            std::byte{0x78}, std::byte{0x56},
            std::byte{0x34}, std::byte{0x12},

            std::byte{0x03}, std::byte{0x00},
            std::byte{0x04}, std::byte{0x00},
            std::byte{0xEF}, std::byte{0xCD},
            std::byte{0xAB}, std::byte{0x90}
        };

        appendChunk(data, FourCC{ "AFID" }, payload);

        const auto result =
            M2ContainerParser::parse(data);

        ASSERT_TRUE(result);

        const auto references =
            result.value().animationReferences();

        ASSERT_EQ(references.size(), 2u);

        EXPECT_EQ(references[0].animationId, 1u);
        EXPECT_EQ(references[0].variationId, 2u);
        EXPECT_EQ(references[0].fileDataId, 0x12345678u);

        EXPECT_EQ(references[1].animationId, 3u);
        EXPECT_EQ(references[1].variationId, 4u);
        EXPECT_EQ(references[1].fileDataId, 0x90ABCDEFu);
    }

    TEST(M2ContainerParserTests, AcceptsMissingDependencies)
    {
        const auto data = makeChunkedModel();

        const auto result =
            M2ContainerParser::parse(data);

        ASSERT_TRUE(result);

        const auto& container = result.value();

        EXPECT_TRUE(container.skinFileIds().empty());
        EXPECT_TRUE(container.textureFileIds().empty());
        EXPECT_TRUE(container.boneFileIds().empty());
        EXPECT_TRUE(container.animationReferences().empty());

        EXPECT_FALSE(
            container.skeletonFileId().has_value());
    }

    TEST(M2ContainerParserTests, AcceptsEmptyDependencyArrays)
    {
        auto data = makeChunkedModel();

        appendFileIdChunk(data, FourCC{ "SFID" }, {});
        appendFileIdChunk(data, FourCC{ "TXID" }, {});
        appendFileIdChunk(data, FourCC{ "BFID" }, {});

        appendChunk(
            data,
            FourCC{ "AFID" },
            std::span<const std::byte>{});

        const auto result =
            M2ContainerParser::parse(data);

        ASSERT_TRUE(result);

        EXPECT_TRUE(result.value().skinFileIds().empty());
        EXPECT_TRUE(result.value().textureFileIds().empty());
        EXPECT_TRUE(result.value().boneFileIds().empty());

        EXPECT_TRUE(
            result.value().animationReferences().empty());
    }

    TEST(M2ContainerParserTests, PreservesUnknownChunks)
    {
        auto data = makeChunkedModel();

        const std::array<std::byte, 3> payload{
            std::byte{1},
            std::byte{2},
            std::byte{3}
        };

        appendChunk(data, FourCC{ "ZZZZ" }, payload);

        const auto result =
            M2ContainerParser::parse(data);

        ASSERT_TRUE(result);

        const auto chunks = result.value().chunks();

        ASSERT_EQ(chunks.size(), 2u);
        EXPECT_EQ(chunks[1].id, FourCC{ "ZZZZ" });

        const auto unknownData =
            result.value().chunkData(1);

        ASSERT_TRUE(unknownData);

        EXPECT_TRUE(std::ranges::equal(
            unknownData.value(), payload));
    }

    TEST(M2ContainerParserTests, AcceptsRepeatedUnknownChunks)
    {
        auto data = makeChunkedModel();

        appendFileIdChunk(
            data, FourCC{ "ZZZZ" }, { 1u });

        appendFileIdChunk(
            data, FourCC{ "ZZZZ" }, { 2u });

        const auto result =
            M2ContainerParser::parse(data);

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value().chunks().size(), 3u);
    }

    TEST(M2ContainerParserTests, OwnsIndependentCopyOfData)
    {
        auto data = makeChunkedModel();

        const auto expected = data;

        const auto result =
            M2ContainerParser::parse(data);

        ASSERT_TRUE(result);

        EXPECT_NE(
            result.value().data().data(),
            data.data());

        std::fill(
            data.begin(),
            data.end(),
            std::byte{ 0 });

        EXPECT_TRUE(std::ranges::equal(
            result.value().data(), expected));
    }

    TEST(M2ContainerParserTests, CopyPreservesModelData)
    {
        const auto data = makeChunkedModel();

        const auto result =
            M2ContainerParser::parse(data);

        ASSERT_TRUE(result);

        const auto copy = result.value();

        EXPECT_NE(
            copy.data().data(),
            result.value().data().data());

        EXPECT_TRUE(std::ranges::equal(
            copy.modelData(),
            result.value().modelData()));

        EXPECT_EQ(
            copy.modelData().data(),
            copy.data().data() + copy.modelOffset());
    }

    TEST(M2ContainerParserTests, CopyPreservesChunkPayload)
    {
        auto data = makeChunkedModel();

        appendFileIdChunk(
            data, FourCC{ "TXID" }, { 123u });

        const auto result =
            M2ContainerParser::parse(data);

        ASSERT_TRUE(result);

        const auto copy = result.value();

        const auto originalPayload =
            result.value().chunkData(1);

        const auto copiedPayload =
            copy.chunkData(1);

        ASSERT_TRUE(originalPayload);
        ASSERT_TRUE(copiedPayload);

        EXPECT_NE(
            originalPayload.value().data(),
            copiedPayload.value().data());

        EXPECT_TRUE(std::ranges::equal(
            originalPayload.value(),
            copiedPayload.value()));
    }

    TEST(M2ContainerParserTests, RejectsEmptyInput)
    {
        const auto result =
            M2ContainerParser::parse(
                std::span<const std::byte>{});

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            ErrorCode::OutOfBounds);
    }

    TEST(M2ContainerParserTests, RejectsInvalidMagic)
    {
        std::vector<std::byte> data;

        appendUint32(data, FourCC{ "TEST" }.value());
        appendUint32(data, 272u);

        const auto result =
            M2ContainerParser::parse(data);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            ErrorCode::InvalidMagic);
    }

    TEST(M2ContainerParserTests, RejectsTruncatedLegacyPrefix)
    {
        std::vector<std::byte> data;

        appendUint32(data, FourCC{ "MD20" }.value());

        const auto result =
            M2ContainerParser::parse(data);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            ErrorCode::OutOfBounds);
    }

    TEST(M2ContainerParserTests, RejectsTruncatedChunkHeader)
    {
        std::vector<std::byte> data;

        appendUint32(data, FourCC{ "MD21" }.value());

        const auto result =
            M2ContainerParser::parse(data);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            ErrorCode::OutOfBounds);
    }

    TEST(M2ContainerParserTests, RejectsTruncatedChunkPayload)
    {
        std::vector<std::byte> data;

        appendUint32(data, FourCC{ "MD21" }.value());
        appendUint32(data, 100u);

        const auto result =
            M2ContainerParser::parse(data);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            ErrorCode::OutOfBounds);
    }

    TEST(M2ContainerParserTests, RejectsEmptyModelChunk)
    {
        std::vector<std::byte> data;

        appendChunk(
            data,
            FourCC{ "MD21" },
            std::span<const std::byte>{});

        const auto result =
            M2ContainerParser::parse(data);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            ErrorCode::OutOfBounds);
    }

    TEST(M2ContainerParserTests, RejectsInvalidEmbeddedMagic)
    {
        std::vector<std::byte> payload;

        appendUint32(payload, FourCC{ "TEST" }.value());
        appendUint32(payload, 272u);

        std::vector<std::byte> data;

        appendChunk(data, FourCC{ "MD21" }, payload);

        const auto result =
            M2ContainerParser::parse(data);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            ErrorCode::InvalidMagic);

        ASSERT_TRUE(result.error().offset.has_value());

        EXPECT_EQ(result.error().offset.value(), 8u);
    }

    TEST(M2ContainerParserTests, RejectsDuplicateModelChunks)
    {
        auto data = makeChunkedModel();

        const auto model = makeModelData();

        appendChunk(data, FourCC{ "MD21" }, model);

        const auto result =
            M2ContainerParser::parse(data);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            ErrorCode::InvalidData);
    }

    TEST(M2ContainerParserTests, RejectsDuplicateDependencyChunks)
    {
        const std::array<FourCC, 5> ids{
            FourCC{"SFID"},
            FourCC{"TXID"},
            FourCC{"BFID"},
            FourCC{"SKID"},
            FourCC{"AFID"}
        };

        for (const auto id : ids)
        {
            SCOPED_TRACE(id.toString());

            auto data = makeChunkedModel();

            if (id == FourCC{ "AFID" })
            {
                appendFileIdChunk(data, id, { 1u, 2u });
                appendFileIdChunk(data, id, { 3u, 4u });
            }
            else
            {
                appendFileIdChunk(data, id, { 1u });
                appendFileIdChunk(data, id, { 2u });
            }

            const auto result =
                M2ContainerParser::parse(data);

            ASSERT_FALSE(result);

            EXPECT_EQ(
                result.error().code,
                ErrorCode::InvalidData);
        }
    }

    TEST(M2ContainerParserTests, RejectsMisalignedFileIdArrays)
    {
        const std::array<FourCC, 3> ids{
            FourCC{"SFID"},
            FourCC{"TXID"},
            FourCC{"BFID"}
        };

        const std::array<std::byte, 3> payload{
            std::byte{1},
            std::byte{2},
            std::byte{3}
        };

        for (const auto id : ids)
        {
            SCOPED_TRACE(id.toString());

            auto data = makeChunkedModel();

            appendChunk(data, id, payload);

            const auto result =
                M2ContainerParser::parse(data);

            ASSERT_FALSE(result);

            EXPECT_EQ(
                result.error().code,
                ErrorCode::InvalidData);
        }
    }

    TEST(M2ContainerParserTests, RejectsInvalidSkeletonChunkSize)
    {
        auto data = makeChunkedModel();

        appendFileIdChunk(
            data, FourCC{ "SKID" }, { 1u, 2u });

        const auto result =
            M2ContainerParser::parse(data);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            ErrorCode::InvalidData);
    }

    TEST(M2ContainerParserTests, RejectsEmptySkeletonChunk)
    {
        auto data = makeChunkedModel();

        appendFileIdChunk(data, FourCC{ "SKID" }, {});

        const auto result =
            M2ContainerParser::parse(data);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            ErrorCode::InvalidData);
    }

    TEST(M2ContainerParserTests, RejectsInvalidAnimationChunkSize)
    {
        auto data = makeChunkedModel();

        appendFileIdChunk(
            data, FourCC{ "AFID" }, { 123u });

        const auto result =
            M2ContainerParser::parse(data);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            ErrorCode::InvalidData);
    }

    TEST(M2ContainerParserTests, RejectsTrailingPartialChunk)
    {
        auto data = makeChunkedModel();

        data.push_back(std::byte{ 0 });

        const auto result =
            M2ContainerParser::parse(data);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            ErrorCode::OutOfBounds);
    }
}