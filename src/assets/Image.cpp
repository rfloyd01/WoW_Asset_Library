#include <wow/assets/Image.h>

#include <limits>
#include <utility>

namespace wow::assets
{
    using core::Error;
    using core::ErrorCode;
    using core::Result;

    Image::Image(
        std::uint32_t width,
        std::uint32_t height,
        std::vector<Rgba8> pixels
    )
        : m_width(width),
        m_height(height),
        m_pixels(std::move(pixels))
    {
    }

    Result<Image> Image::create(
        std::uint32_t width,
        std::uint32_t height
    )
    {
        if (width == 0 || height == 0)
        {
            return Result<Image>::failure(
                Error{
                    ErrorCode::InvalidArgument,
                    "Image dimensions must be nonzero.",
                    std::nullopt
                }
            );
        }

        const std::uint64_t pixelCount =
            static_cast<std::uint64_t>(width)
            * height;

        std::vector<Rgba8> pixels;

        if (pixelCount > pixels.max_size() ||
            pixelCount >
            std::numeric_limits<std::size_t>::max()
            / sizeof(Rgba8))
        {
            return Result<Image>::failure(
                Error{
                    ErrorCode::InvalidArgument,
                    "Image dimensions exceed buffer capacity.",
                    std::nullopt
                }
            );
        }

        pixels.resize(
            static_cast<std::size_t>(pixelCount)
        );

        return Result<Image>::success(
            Image(
                width,
                height,
                std::move(pixels)
            )
        );
    }

    std::uint32_t Image::width() const noexcept
    {
        return m_width;
    }

    std::uint32_t Image::height() const noexcept
    {
        return m_height;
    }

    TextureFormat Image::format() const noexcept
    {
        return TextureFormat::RGBA8;
    }

    std::size_t Image::pixelCount() const noexcept
    {
        return m_pixels.size();
    }

    std::size_t Image::dataSize() const noexcept
    {
        return m_pixels.size() * sizeof(Rgba8);
    }

    std::span<Rgba8> Image::pixels() & noexcept
    {
        return m_pixels;
    }

    std::span<const Rgba8>
        Image::pixels() const & noexcept
    {
        return m_pixels;
    }

    std::span<const std::byte>
        Image::data() const & noexcept
    {
        return std::as_bytes(
            std::span<const Rgba8>{m_pixels}
        );
    }
}