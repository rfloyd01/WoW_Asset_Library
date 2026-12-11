#include <wow/formats/blp/BlpTexture.h>

#include <utility>

namespace wow::formats::blp
{
    using core::Error;
    using core::ErrorCode;
    using core::Result;

    BlpTexture::BlpTexture(
        BlpHeader header,
        assets::TextureFormat format,
        std::vector<BlpMipmap> mipmaps,
        std::vector<std::byte> data
    )
        : m_header(std::move(header)),
        m_format(format),
        m_mipmaps(std::move(mipmaps)),
        m_data(std::move(data))
    {
    }

    const BlpHeader&
        BlpTexture::header() const & noexcept
    {
        return m_header;
    }

    assets::TextureFormat
        BlpTexture::format() const noexcept
    {
        return m_format;
    }

    std::uint32_t
        BlpTexture::width() const noexcept
    {
        return m_header.width;
    }

    std::uint32_t
        BlpTexture::height() const noexcept
    {
        return m_header.height;
    }

    std::size_t
        BlpTexture::mipmapCount() const noexcept
    {
        return m_mipmaps.size();
    }

    std::span<const BlpMipmap>
        BlpTexture::mipmaps() const & noexcept
    {
        return m_mipmaps;
    }

    std::span<const std::byte>
        BlpTexture::data() const & noexcept
    {
        return m_data;
    }

    std::size_t
        BlpTexture::dataSize() const noexcept
    {
        return m_data.size();
    }

    Result<std::span<const std::byte>>
        BlpTexture::mipmapData(
            std::size_t level
        ) const &
    {
        using ByteSpan = std::span<const std::byte>;

        if (level >= m_mipmaps.size())
        {
            return Result<ByteSpan>::failure(
                Error{
                    ErrorCode::OutOfBounds,
                    "Requested BLP mipmap does not exist.",
                    std::nullopt
                }
            );
        }

        const auto& mipmap = m_mipmaps[level];

        if (mipmap.offset > m_data.size() ||
            mipmap.size > m_data.size() - mipmap.offset)
        {
            return Result<ByteSpan>::failure(
                Error{
                    ErrorCode::InvalidData,
                    "BLP mipmap exceeds owned payload.",
                    mipmap.offset
                }
            );
        }

        return Result<ByteSpan>::success(
            ByteSpan{ m_data }.subspan(
                mipmap.offset,
                mipmap.size
            )
        );
    }
}