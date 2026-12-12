#pragma once
#include "BinaryFixture.h"
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>
#include "wow/formats/m2/M2Header.h"

namespace wow::tests::fixtures
{
    inline void writeArray(
        Bytes& data,
        std::size_t offset,
        std::uint32_t count,
        std::uint32_t dataOffset)
    {
        writeUInt32(data, offset, count);
        writeUInt32(data, offset + 4, dataOffset);
    }

    inline void appendChunk(
        Bytes& data,
        const char(&magic)[5],
        std::span<const std::byte> payload)
    {
        const auto offset = data.size();

        data.resize(offset + 8);

        writeMagic(data, offset, magic);

        writeUInt32(
            data,
            offset + 4,
            static_cast<std::uint32_t>(
                payload.size()));

        data.insert(
            data.end(),
            payload.begin(),
            payload.end());
    }

    inline constexpr std::size_t M2NameOffset = 304;
    inline constexpr std::size_t M2VertexOffset = 320;
    inline constexpr std::size_t M2MaterialOffset = 464;
    inline constexpr std::size_t M2TextureOffset = 468;
    inline constexpr std::size_t M2LookupOffset = 484;
    inline constexpr std::size_t M2FilenameOffset = 486;

    inline void writeVertex(
        Bytes& data,
        std::size_t offset,
        float x,
        float y,
        float z,
        float u,
        float v)
    {
        // Position.
        writeFloat(data, offset, x);
        writeFloat(data, offset + 4, y);
        writeFloat(data, offset + 8, z);

        // Bone weights.
        data.at(offset + 12) =
            static_cast<std::byte>(255);

        // Normal.
        writeFloat(data, offset + 20, 0.0f);
        writeFloat(data, offset + 24, 0.0f);
        writeFloat(data, offset + 28, 1.0f);

        // UV channel 0.
        writeFloat(data, offset + 32, u);
        writeFloat(data, offset + 36, v);

        // UV channel 1.
        writeFloat(data, offset + 40, 0.25f);
        writeFloat(data, offset + 44, 0.75f);
    }

    inline Bytes makeLegacyM2()
    {
        constexpr char name[] = "LoaderTest";

        constexpr char filename[] =
            "world/test/sample.blp";

        Bytes data(
            M2FilenameOffset + sizeof(filename));

        // Native M2 header.
        writeMagic(data, 0, "MD20");

        writeUInt32(
            data,
            4,
            formats::m2::M2SupportedVersion);

        // Model name.
        writeArray(
            data,
            8,
            sizeof(name),
            M2NameOffset);

        // Vertex array.
        writeArray(
            data,
            60,
            3,
            M2VertexOffset);

        // Skin profile count.
        writeUInt32(data, 68, 1);

        // Texture array.
        writeArray(
            data,
            80,
            1,
            M2TextureOffset);

        // Material array.
        writeArray(
            data,
            112,
            1,
            M2MaterialOffset);

        // Texture lookup array.
        writeArray(
            data,
            128,
            1,
            M2LookupOffset);

        // Bounding box maximum.
        writeFloat(data, 172, 1.0f);
        writeFloat(data, 176, 1.0f);

        // Model name.
        for (std::size_t i = 0;
            i < sizeof(name);
            ++i)
        {
            data.at(M2NameOffset + i) =
                static_cast<std::byte>(
                    static_cast<unsigned char>(
                        name[i]));
        }

        // Triangle vertices.
        writeVertex(
            data,
            M2VertexOffset,
            0, 0, 0,
            0, 0);

        writeVertex(
            data,
            M2VertexOffset + 48,
            1, 0, 0,
            1, 0);

        writeVertex(
            data,
            M2VertexOffset + 96,
            0, 1, 0,
            0, 1);

        // Material: masked and two-sided.
        writeUInt16(
            data,
            M2MaterialOffset,
            4);

        writeUInt16(
            data,
            M2MaterialOffset + 2,
            1);

        // Texture type: explicit texture.
        writeUInt32(
            data,
            M2TextureOffset,
            0);

        // Texture flags: repeat U and V.
        writeUInt32(
            data,
            M2TextureOffset + 4,
            3);

        // Texture filename descriptor.
        writeArray(
            data,
            M2TextureOffset + 8,
            sizeof(filename),
            M2FilenameOffset);

        // Texture lookup entry.
        writeUInt16(
            data,
            M2LookupOffset,
            0);

        // Texture filename.
        for (std::size_t i = 0;
            i < sizeof(filename);
            ++i)
        {
            data.at(M2FilenameOffset + i) =
                static_cast<std::byte>(
                    static_cast<unsigned char>(
                        filename[i]));
        }

        return data;
    }

    inline Bytes makeChunkedM2()
    {
        const auto modelData =
            makeLegacyM2();

        Bytes data;

        appendChunk(
            data,
            "MD21",
            modelData);

        Bytes skinIds(4);

        writeUInt32(skinIds, 0, 500);

        appendChunk(
            data,
            "SFID",
            skinIds);

        Bytes textureIds(4);

        writeUInt32(textureIds, 0, 100);

        appendChunk(
            data,
            "TXID",
            textureIds);

        return data;
    }

    inline constexpr std::size_t SkinLookupOffset = 56;
    inline constexpr std::size_t SkinIndicesOffset = 62;
    inline constexpr std::size_t SkinBonesOffset = 68;
    inline constexpr std::size_t SkinSubmeshOffset = 80;
    inline constexpr std::size_t SkinUnitOffset = 128;

    inline Bytes makeSkin()
    {
        Bytes data(152);

        writeMagic(data, 0, "SKIN");

        // Vertex lookup descriptor.
        writeArray(
            data,
            4,
            3,
            SkinLookupOffset);

        // Triangle index descriptor.
        writeArray(
            data,
            12,
            3,
            SkinIndicesOffset);

        // Bone index descriptor.
        writeArray(
            data,
            20,
            3,
            SkinBonesOffset);

        // Submesh descriptor.
        writeArray(
            data,
            28,
            1,
            SkinSubmeshOffset);

        // Texture unit descriptor.
        writeArray(
            data,
            36,
            1,
            SkinUnitOffset);

        // Non-identity vertex lookup.
        writeUInt16(
            data,
            SkinLookupOffset,
            2);

        writeUInt16(
            data,
            SkinLookupOffset + 2,
            0);

        writeUInt16(
            data,
            SkinLookupOffset + 4,
            1);

        // Raw triangle indices.
        writeUInt16(
            data,
            SkinIndicesOffset,
            1);

        writeUInt16(
            data,
            SkinIndicesOffset + 2,
            2);

        writeUInt16(
            data,
            SkinIndicesOffset + 4,
            0);

        // Submesh ID.
        writeUInt16(
            data,
            SkinSubmeshOffset,
            7);

        // Vertex count.
        writeUInt16(
            data,
            SkinSubmeshOffset + 6,
            3);

        // Triangle index count.
        writeUInt16(
            data,
            SkinSubmeshOffset + 10,
            3);

        // Texture unit flags.
        data.at(SkinUnitOffset) =
            static_cast<std::byte>(16);

        // Shader ID.
        writeUInt16(
            data,
            SkinUnitOffset + 2,
            16);

        // Color index: no color track.
        writeUInt16(
            data,
            SkinUnitOffset + 8,
            0xFFFF);

        // Texture count.
        writeUInt16(
            data,
            SkinUnitOffset + 14,
            1);

        return data;
    }
}
