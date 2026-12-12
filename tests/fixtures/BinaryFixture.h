#pragma once
#include <bit>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace wow::tests::fixtures
{
    using Bytes = std::vector<std::byte>;

    inline void writeUInt16(
        Bytes& data,
        std::size_t offset,
        std::uint16_t value)
    {
        data.at(offset) =
            static_cast<std::byte>(
                value & 0xFF);

        data.at(offset + 1) =
            static_cast<std::byte>(
                (value >> 8) & 0xFF);
    }

    inline void writeUInt32(
        Bytes& data,
        std::size_t offset,
        std::uint32_t value)
    {
        for (std::size_t i = 0; i < 4; ++i)
        {
            data.at(offset + i) =
                static_cast<std::byte>(
                    (value >> (i * 8)) & 0xFF);
        }
    }

    inline void writeFloat(
        Bytes& data,
        std::size_t offset,
        float value)
    {
        writeUInt32(
            data,
            offset,
            std::bit_cast<std::uint32_t>(value));
    }

    inline void writeMagic(
        Bytes& data,
        std::size_t offset,
        const char(&magic)[5])
    {
        for (std::size_t i = 0; i < 4; ++i)
        {
            data.at(offset + i) =
                static_cast<std::byte>(
                    static_cast<unsigned char>(
                        magic[i]));
        }
    }

    inline void writeUInt8(Bytes& data, std::size_t offset, std::uint8_t value)
    {
        data.at(offset) = static_cast<std::byte>(value);
    }
}
