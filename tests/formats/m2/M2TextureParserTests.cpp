#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <limits>
#include <string_view>
#include <vector>

#include "wow/core/Error.h"
#include "wow/formats/m2/M2TextureParser.h"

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
                        (value >> (8 * i)) & 0xFFu));
            }
        }

        void appendString(
            std::vector<std::byte>& data,
            std::string_view value,
            bool nullTerminate = true)
        {
            for (const char character : value)
            {
                data.push_back(
                    static_cast<std::byte>(
                        static_cast<unsigned char>(
                            character)));
            }

            if (nullTerminate)
            {
                data.push_back(std::byte{ 0 });
            }
        }

        std::vector<std::byte> makeRecord(
            std::uint32_t type = 0,
            std::uint32_t flags = 3,
            std::uint32_t filenameLength = 0,
            std::uint32_t filenameOffset = 0)
        {
            std::vector<std::byte> data;

            appendUint32(data, type);
            appendUint32(data, flags);
            appendUint32(data, filenameLength);
            appendUint32(data, filenameOffset);

            return data;
        }

        std::vector<std::byte> makeNamedTexture(
            std::string_view filename)
        {
            auto data = makeRecord(
                0,
                3,
                static_cast<std::uint32_t>(
                    filename.size() + 1),
                16);

            appendString(data, filename);

            return data;
        }
    }

    TEST(M2TextureParserTests, ReadsCompleteRecord)
    {
        const auto data = makeRecord(5, 3);

        ASSERT_EQ(data.size(), M2TextureRecordSize);

        io::BinaryReader reader{ data };

        const auto result =
            M2TextureParser::read(reader, data);

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value().type, 5u);
        EXPECT_EQ(result.value().flags, 3u);
        EXPECT_EQ(reader.position(), 16u);
        EXPECT_TRUE(reader.eof());
    }

    TEST(M2TextureParserTests, ReadsZeroInitializedRecord)
    {
        const auto data = makeRecord(0, 0);

        io::BinaryReader reader{ data };

        const auto result =
            M2TextureParser::read(reader, data);

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value(), M2Texture{});
    }

    TEST(M2TextureParserTests, PreservesMaximumUnsignedValues)
    {
        const auto data =
            makeRecord(0xFFFFFFFFu, 0xFFFFFFFFu);

        io::BinaryReader reader{ data };

        const auto result =
            M2TextureParser::read(reader, data);

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value().type, 0xFFFFFFFFu);
        EXPECT_EQ(result.value().flags, 0xFFFFFFFFu);
    }

    TEST(M2TextureParserTests, PreservesIndividualFlagBits)
    {
        for (unsigned int bit = 0; bit < 32; ++bit)
        {
            SCOPED_TRACE(bit);

            const std::uint32_t flags =
                std::uint32_t{ 1 } << bit;

            const auto data = makeRecord(0, flags);

            io::BinaryReader reader{ data };

            const auto result =
                M2TextureParser::read(reader, data);

            ASSERT_TRUE(result);

            EXPECT_EQ(result.value().flags, flags);
        }
    }

    TEST(M2TextureParserTests, PreservesFilenameDescriptor)
    {
        const auto data = makeNamedTexture("rock.blp");

        io::BinaryReader reader{ data };

        const auto result =
            M2TextureParser::read(reader, data);

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value().filenameDescriptor,
            (io::ArrayDescriptor{ 9, 16 }));
    }

    TEST(M2TextureParserTests, PreservesEmptyDescriptorOffset)
    {
        const auto data =
            makeRecord(0, 3, 0, 0xFFFFFFFFu);

        io::BinaryReader reader{ data };

        const auto result =
            M2TextureParser::read(reader, data);

        ASSERT_TRUE(result);

        EXPECT_TRUE(result.value().filename.empty());

        EXPECT_EQ(
            result.value().filenameDescriptor.offset,
            0xFFFFFFFFu);
    }

    TEST(M2TextureParserTests, DecodesEmbeddedFilename)
    {
        const auto data = makeNamedTexture("rock.blp");

        io::BinaryReader reader{ data };

        const auto result =
            M2TextureParser::read(reader, data);

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value().filename, "rock.blp");
    }

    TEST(M2TextureParserTests, PreservesPathAndCapitalization)
    {
        constexpr std::string_view path =
            R"(World\Kalimdor\Desolace\Rock.BLP)";

        const auto data = makeNamedTexture(path);

        io::BinaryReader reader{ data };

        const auto result =
            M2TextureParser::read(reader, data);

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value().filename, path);
    }

    TEST(M2TextureParserTests, DecodesEmptyFilename)
    {
        const auto data = makeRecord();

        io::BinaryReader reader{ data };

        const auto result =
            M2TextureParser::read(reader, data);

        ASSERT_TRUE(result);

        EXPECT_TRUE(result.value().filename.empty());
    }

    TEST(M2TextureParserTests, DecodesNullOnlyFilename)
    {
        const auto data = makeNamedTexture("");

        io::BinaryReader reader{ data };

        const auto result =
            M2TextureParser::read(reader, data);

        ASSERT_TRUE(result);

        EXPECT_TRUE(result.value().filename.empty());

        EXPECT_EQ(
            result.value().filenameDescriptor.count,
            1u);
    }

    TEST(M2TextureParserTests, DecodesFilenameOutsideReaderView)
    {
        const auto data = makeNamedTexture("rock.blp");

        const std::span<const std::byte> record{
            data.data(),
            M2TextureRecordSize
        };

        io::BinaryReader reader{ record };

        const auto result =
            M2TextureParser::read(reader, data);

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value().filename, "rock.blp");
        EXPECT_TRUE(reader.eof());
    }

    TEST(M2TextureParserTests, DecodesFilenameBeforeRecord)
    {
        std::vector<std::byte> data;

        appendString(data, "rock.blp");

        const auto record = makeRecord(0, 3, 9, 0);

        data.insert(
            data.end(),
            record.begin(),
            record.end());

        io::BinaryReader reader{ data };

        ASSERT_TRUE(reader.seek(9));

        const auto result =
            M2TextureParser::read(reader, data);

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value().filename, "rock.blp");
        EXPECT_EQ(reader.position(), 25u);
    }

    TEST(M2TextureParserTests, RejectsMissingNullTerminator)
    {
        auto data = makeRecord(0, 3, 8, 16);

        appendString(data, "rock.blp", false);

        io::BinaryReader reader{ data };

        const auto result =
            M2TextureParser::read(reader, data);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidData);

        ASSERT_TRUE(result.error().offset.has_value());

        EXPECT_EQ(*result.error().offset, 23u);
    }

    TEST(M2TextureParserTests, RejectsEmbeddedNull)
    {
        auto data = makeRecord(0, 3, 4, 16);

        data.insert(
            data.end(),
            {
                std::byte{0x41},
                std::byte{0},
                std::byte{0x42},
                std::byte{0}
            });

        io::BinaryReader reader{ data };

        const auto result =
            M2TextureParser::read(reader, data);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidData);

        ASSERT_TRUE(result.error().offset.has_value());

        EXPECT_EQ(*result.error().offset, 17u);
    }

    TEST(M2TextureParserTests, RejectsFilenameOffsetOutsideModel)
    {
        const auto data = makeRecord(0, 3, 1, 100);

        io::BinaryReader reader{ data };

        const auto result =
            M2TextureParser::read(reader, data);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::OutOfBounds);
    }

    TEST(M2TextureParserTests, RejectsTruncatedFilename)
    {
        auto data = makeRecord(0, 3, 20, 16);

        appendString(data, "rock.blp");

        io::BinaryReader reader{ data };

        const auto result =
            M2TextureParser::read(reader, data);

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::OutOfBounds);
    }

    TEST(M2TextureParserTests, RejectsExcessiveFilenameLength)
    {
        const auto data =
            makeRecord(0, 3, 0xFFFFFFFFu, 16);

        io::BinaryReader reader{ data };

        const auto result =
            M2TextureParser::read(reader, data);

        EXPECT_FALSE(result);
    }

    TEST(M2TextureParserTests, RejectsEveryTruncatedRecord)
    {
        const auto record = makeRecord();

        for (std::size_t size = 0;
            size < M2TextureRecordSize;
            ++size)
        {
            SCOPED_TRACE(size);

            const std::span<const std::byte> data{
                record.data(), size
            };

            io::BinaryReader reader{ data };

            const auto result =
                M2TextureParser::read(reader, data);

            ASSERT_FALSE(result);

            EXPECT_EQ(
                result.error().code,
                core::ErrorCode::OutOfBounds);

            EXPECT_EQ(reader.position(), 0u);
        }
    }

    TEST(M2TextureParserTests, ReadsFromNonzeroPosition)
    {
        std::vector<std::byte> data(32);

        const auto record = makeRecord(7, 3);

        data.insert(
            data.end(),
            record.begin(),
            record.end());

        io::BinaryReader reader{ data };

        ASSERT_TRUE(reader.seek(32));

        const auto result =
            M2TextureParser::read(reader, data);

        ASSERT_TRUE(result);

        EXPECT_EQ(result.value().type, 7u);
        EXPECT_EQ(reader.position(), 48u);
    }

    TEST(M2TextureParserTests, LeavesFilenameBytesUnread)
    {
        const auto data = makeNamedTexture("rock.blp");

        io::BinaryReader reader{ data };

        const auto result =
            M2TextureParser::read(reader, data);

        ASSERT_TRUE(result);

        EXPECT_EQ(reader.position(), 16u);
        EXPECT_EQ(reader.remaining(), 9u);
    }

    TEST(M2TextureParserTests, InvalidFilenamePreservesPosition)
    {
        std::vector<std::byte> data(32);

        const auto record =
            makeRecord(0, 3, 1, 1000);

        data.insert(
            data.end(),
            record.begin(),
            record.end());

        io::BinaryReader reader{ data };

        ASSERT_TRUE(reader.seek(32));

        const auto result =
            M2TextureParser::read(reader, data);

        ASSERT_FALSE(result);

        EXPECT_EQ(reader.position(), 32u);
    }

    TEST(M2TextureParserTests, MissingTerminatorPreservesPosition)
    {
        auto data = makeRecord(0, 3, 1, 16);

        data.push_back(std::byte{ 0x41 });

        io::BinaryReader reader{ data };

        const auto result =
            M2TextureParser::read(reader, data);

        ASSERT_FALSE(result);

        EXPECT_EQ(reader.position(), 0u);
    }

    TEST(M2TextureParserTests, ReadsConsecutiveRecords)
    {
        auto data = makeRecord(1, 2);

        const auto second = makeRecord(3, 4);

        data.insert(
            data.end(),
            second.begin(),
            second.end());

        io::BinaryReader reader{ data };

        const auto firstResult =
            M2TextureParser::read(reader, data);

        const auto secondResult =
            M2TextureParser::read(reader, data);

        ASSERT_TRUE(firstResult);
        ASSERT_TRUE(secondResult);

        EXPECT_EQ(firstResult.value().type, 1u);
        EXPECT_EQ(secondResult.value().type, 3u);
        EXPECT_EQ(reader.position(), 32u);
    }

    TEST(M2TextureParserTests, ParsesEmptyArray)
    {
        const auto result =
            M2TextureParser::parse(
                {}, io::ArrayDescriptor{ 0, 0 });

        ASSERT_TRUE(result);

        EXPECT_TRUE(result.value().empty());
    }

    TEST(M2TextureParserTests, EmptyArrayIgnoresOffset)
    {
        const auto result =
            M2TextureParser::parse(
                {}, io::ArrayDescriptor{ 0, 0xFFFFFFFFu });

        ASSERT_TRUE(result);

        EXPECT_TRUE(result.value().empty());
    }

    TEST(M2TextureParserTests, ParsesSingleTexture)
    {
        const auto data = makeNamedTexture("rock.blp");

        const auto result =
            M2TextureParser::parse(
                data, io::ArrayDescriptor{ 1, 0 });

        ASSERT_TRUE(result);

        ASSERT_EQ(result.value().size(), 1u);

        EXPECT_EQ(
            result.value()[0].filename,
            "rock.blp");
    }

    TEST(M2TextureParserTests, ParsesArrayAtNonzeroOffset)
    {
        std::vector<std::byte> data(64);

        const auto record = makeRecord(0, 3, 9, 80);

        data.insert(
            data.end(),
            record.begin(),
            record.end());

        appendString(data, "rock.blp");

        const auto result =
            M2TextureParser::parse(
                data, io::ArrayDescriptor{ 1, 64 });

        ASSERT_TRUE(result);

        ASSERT_EQ(result.value().size(), 1u);

        EXPECT_EQ(
            result.value()[0].filename,
            "rock.blp");
    }

    TEST(M2TextureParserTests, ParsesMultipleNamedTextures)
    {
        auto data = makeRecord(0, 3, 6, 32);

        const auto second = makeRecord(0, 1, 6, 38);

        data.insert(
            data.end(),
            second.begin(),
            second.end());

        appendString(data, "a.blp");
        appendString(data, "b.blp");

        const auto result =
            M2TextureParser::parse(
                data, io::ArrayDescriptor{ 2, 0 });

        ASSERT_TRUE(result);

        ASSERT_EQ(result.value().size(), 2u);

        EXPECT_EQ(result.value()[0].filename, "a.blp");
        EXPECT_EQ(result.value()[1].filename, "b.blp");

        EXPECT_EQ(result.value()[0].flags, 3u);
        EXPECT_EQ(result.value()[1].flags, 1u);
    }

    TEST(M2TextureParserTests, AllowsSharedFilenameData)
    {
        auto data = makeRecord(0, 3, 6, 32);

        const auto second = makeRecord(0, 1, 6, 32);

        data.insert(
            data.end(),
            second.begin(),
            second.end());

        appendString(data, "a.blp");

        const auto result =
            M2TextureParser::parse(
                data, io::ArrayDescriptor{ 2, 0 });

        ASSERT_TRUE(result);

        ASSERT_EQ(result.value().size(), 2u);

        EXPECT_EQ(result.value()[0].filename, "a.blp");
        EXPECT_EQ(result.value()[1].filename, "a.blp");

        EXPECT_NE(
            result.value()[0].flags,
            result.value()[1].flags);
    }

    TEST(M2TextureParserTests, ParsesMixedFilenameReferences)
    {
        auto data = makeRecord(0, 3, 6, 32);

        const auto second = makeRecord(5, 0, 0, 0);

        data.insert(
            data.end(),
            second.begin(),
            second.end());

        appendString(data, "a.blp");

        const auto result =
            M2TextureParser::parse(
                data, io::ArrayDescriptor{ 2, 0 });

        ASSERT_TRUE(result);

        ASSERT_EQ(result.value().size(), 2u);

        EXPECT_EQ(result.value()[0].filename, "a.blp");
        EXPECT_TRUE(result.value()[1].filename.empty());
        EXPECT_EQ(result.value()[1].type, 5u);
    }

    TEST(M2TextureParserTests, PreservesDuplicateRecords)
    {
        auto data = makeRecord();

        const auto second = makeRecord();

        data.insert(
            data.end(),
            second.begin(),
            second.end());

        const auto result =
            M2TextureParser::parse(
                data, io::ArrayDescriptor{ 2, 0 });

        ASSERT_TRUE(result);

        ASSERT_EQ(result.value().size(), 2u);

        EXPECT_EQ(
            result.value()[0],
            result.value()[1]);
    }

    TEST(M2TextureParserTests, OwnsDecodedFilename)
    {
        const auto result = []()
            {
                const auto data =
                    makeNamedTexture("rock.blp");

                return M2TextureParser::parse(
                    data, io::ArrayDescriptor{ 1, 0 });
            }();

        ASSERT_TRUE(result);

        ASSERT_EQ(result.value().size(), 1u);

        EXPECT_EQ(
            result.value()[0].filename,
            "rock.blp");
    }

    TEST(M2TextureParserTests, RejectsTruncatedArray)
    {
        const auto data = makeRecord();

        const auto result =
            M2TextureParser::parse(
                data, io::ArrayDescriptor{ 2, 0 });

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::OutOfBounds);
    }

    TEST(M2TextureParserTests, RejectsInvalidArrayOffset)
    {
        const auto data = makeRecord();

        const auto result =
            M2TextureParser::parse(
                data, io::ArrayDescriptor{ 1, 100 });

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::OutOfBounds);
    }

    TEST(M2TextureParserTests, RejectsNonemptyArrayAtEnd)
    {
        const auto data = makeRecord();

        const auto result =
            M2TextureParser::parse(
                data, io::ArrayDescriptor{ 1, 16 });

        EXPECT_FALSE(result);
    }

    TEST(M2TextureParserTests, RejectsMaximumArrayOffset)
    {
        const auto data = makeRecord();

        const auto result =
            M2TextureParser::parse(
                data, io::ArrayDescriptor{ 1, 0xFFFFFFFFu });

        EXPECT_FALSE(result);
    }

    TEST(M2TextureParserTests, RejectsExcessiveArrayCount)
    {
        const auto data = makeRecord();

        const auto result =
            M2TextureParser::parse(
                data, io::ArrayDescriptor{ 0xFFFFFFFFu, 0 });

        EXPECT_FALSE(result);
    }

    TEST(M2TextureParserTests, RejectsInvalidSecondTexture)
    {
        auto data = makeRecord();

        const auto second =
            makeRecord(0, 3, 1, 1000);

        data.insert(
            data.end(),
            second.begin(),
            second.end());

        const auto result =
            M2TextureParser::parse(
                data, io::ArrayDescriptor{ 2, 0 });

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::OutOfBounds);
    }

    TEST(M2TextureParserTests, PreservesAbsoluteFilenameErrorOffset)
    {
        std::vector<std::byte> data(64);

        const auto record = makeRecord(0, 3, 1, 80);

        data.insert(
            data.end(),
            record.begin(),
            record.end());

        data.push_back(std::byte{ 0x41 });

        const auto result =
            M2TextureParser::parse(
                data, io::ArrayDescriptor{ 1, 64 });

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidData);

        ASSERT_TRUE(result.error().offset.has_value());

        EXPECT_EQ(*result.error().offset, 80u);
    }

    TEST(M2TextureParserTests, DecodesDesolaceRockTexture)
    {
        constexpr std::uint32_t textureOffset = 9664;

        std::vector<std::byte> modelData(
            textureOffset,
            std::byte{ 0xCC });

        modelData.insert(
            modelData.end(),
            {
                // Texture type = 0
                std::byte{0x00}, std::byte{0x00},
                std::byte{0x00}, std::byte{0x00},

                // Texture flags = 3
                std::byte{0x03}, std::byte{0x00},
                std::byte{0x00}, std::byte{0x00},

                // Filename length = 0
                std::byte{0x00}, std::byte{0x00},
                std::byte{0x00}, std::byte{0x00},

                // Filename offset = 9680 (0x25D0)
                std::byte{0xD0}, std::byte{0x25},
                std::byte{0x00}, std::byte{0x00}
            });

        const auto result =
            M2TextureParser::parse(
                modelData,
                io::ArrayDescriptor{ 1, textureOffset });

        ASSERT_TRUE(result);

        ASSERT_EQ(result.value().size(), 1u);

        const auto& texture = result.value()[0];

        EXPECT_EQ(texture.type, 0u);
        EXPECT_EQ(texture.flags, 3u);

        EXPECT_EQ(
            texture.filenameDescriptor.count,
            0u);

        EXPECT_EQ(
            texture.filenameDescriptor.offset,
            9680u);

        EXPECT_TRUE(texture.filename.empty());
    }
}