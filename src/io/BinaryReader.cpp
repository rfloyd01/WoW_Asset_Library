#include <wow/io/BinaryReader.h>

#include <utility>

namespace wow::io
{
    using core::Error;
    using core::ErrorCode;
    using core::Result;

    BinaryReader::BinaryReader(
        std::span<const std::byte> data,
        std::optional<std::size_t> baseOffset
    ) noexcept
        : m_data(data), m_baseOffset(baseOffset)
    {
    }

    Result<std::span<const std::byte>>
        BinaryReader::readBytes(std::size_t count)
    {
        auto result = readBytesAt(m_position, count);

        if (result)
        {
            m_position += count;
        }

        return result;
    }

    Result<std::span<const std::byte>>
        BinaryReader::readBytesAt(
            std::size_t offset,
            std::size_t count
        ) const
    {
        if (!contains(offset, count))
        {
            return Result<
                std::span<const std::byte>
            >::failure(
                Error{
                    ErrorCode::OutOfBounds,
                    "Byte range exceeds binary data.",
                    core::absoluteOffset(m_baseOffset, offset)
                }
            );
        }

        return Result<
            std::span<const std::byte>
        >::success(
            m_data.subspan(offset, count)
        );
    }

    Result<void> BinaryReader::seek(
        std::size_t offset
    )
    {
        if (offset > m_data.size())
        {
            return Result<void>::failure(
                Error{
                    ErrorCode::OutOfBounds,
                    "Seek position exceeds binary data.",
                    core::absoluteOffset(m_baseOffset, offset)
                }
            );
        }

        m_position = offset;

        return Result<void>::success();
    }

    Result<void> BinaryReader::skip(
        std::size_t count
    )
    {
        if (count > remaining())
        {
            return Result<void>::failure(
                Error{
                    ErrorCode::OutOfBounds,
                    "Skip exceeds remaining binary data.",
                    absolutePosition()
                }
            );
        }

        m_position += count;

        return Result<void>::success();
    }

    Result<BinaryReader> BinaryReader::subReader(
        std::size_t offset,
        std::size_t count
    ) const
    {
        auto result = readBytesAt(offset, count);

        if (!result)
        {
            return Result<BinaryReader>::failure(std::move(result).error());
        }

        return Result<BinaryReader>::success(
            BinaryReader(result.value(), core::absoluteOffset(m_baseOffset, offset))
        );
    }

    std::size_t BinaryReader::position() const noexcept
    {
        return m_position;
    }

    std::size_t BinaryReader::size() const noexcept
    {
        return m_data.size();
    }

    std::size_t BinaryReader::remaining() const noexcept
    {
        return m_data.size() - m_position;
    }

    bool BinaryReader::eof() const noexcept
    {
        return m_position == m_data.size();
    }

    bool BinaryReader::contains(
        std::size_t offset,
        std::size_t count
    ) const noexcept
    {
        return offset <= m_data.size() &&
            count <= m_data.size() - offset;
    }
}