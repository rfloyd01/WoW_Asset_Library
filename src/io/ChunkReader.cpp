#include "wow/io/ChunkReader.h"

#include "wow/core/Error.h"

namespace wow::io
{
    ChunkReader::ChunkReader(
        std::span<const std::byte> data,
        std::optional<std::size_t> baseOffset) noexcept
        : m_data(data), m_baseOffset(baseOffset)
    {
    }

    core::Result<ChunkView> ChunkReader::peekNext() const
    {
        if (remaining() < ChunkHeaderSize)
        {
            return core::Result<ChunkView>::failure({
                core::ErrorCode::OutOfBounds,
                "Insufficient data for chunk header.",
                absolutePosition()
                });
        }

        const BinaryReader reader{ m_data, m_baseOffset };

        const auto id = reader
            .readAt<std::uint32_t>(m_position)
            .value();

        const auto payloadSize = reader
            .readAt<std::uint32_t>(m_position + 4)
            .value();

        const std::size_t payloadOffset =
            m_position + ChunkHeaderSize;

        const std::size_t availablePayloadSize =
            remaining() - ChunkHeaderSize;

        if (payloadSize > availablePayloadSize)
        {
            return core::Result<ChunkView>::failure({
                core::ErrorCode::OutOfBounds,
                "Chunk payload exceeds available data.",
                core::absoluteOffset(m_baseOffset, payloadOffset)
                });
        }

        ChunkView chunk;

        chunk.id = FourCC{ id };
        chunk.size = payloadSize;
        chunk.headerOffset = m_position;
        chunk.payloadOffset = payloadOffset;
        chunk.baseOffset = m_baseOffset;

        chunk.payload = m_data.subspan(
            payloadOffset,
            payloadSize);

        return core::Result<ChunkView>::success(chunk);
    }

    core::Result<ChunkView> ChunkReader::readNext()
    {
        auto result = peekNext();

        if (!result)
        {
            return result;
        }

        const auto& chunk = result.value();

        m_position =
            chunk.payloadOffset + chunk.payload.size();

        return result;
    }

    std::size_t ChunkReader::position() const noexcept
    {
        return m_position;
    }

    std::size_t ChunkReader::size() const noexcept
    {
        return m_data.size();
    }

    std::size_t ChunkReader::remaining() const noexcept
    {
        return m_data.size() - m_position;
    }

    bool ChunkReader::eof() const noexcept
    {
        return m_position == m_data.size();
    }

    void ChunkReader::reset() noexcept
    {
        m_position = 0;
    }
}