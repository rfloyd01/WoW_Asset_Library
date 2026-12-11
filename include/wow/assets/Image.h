#pragma once

#include <wow/assets/Rgba8.h>
#include <wow/assets/TextureFormat.h>
#include <wow/core/Result.h>

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace wow::assets
{
    class Image
    {
    public:
        // Borrowed views/references require a live lvalue owner. Assignment,
        // move and destruction invalidate the borrowing contract. Copies own
        // independent storage; moved-from objects may be destroyed or assigned.

        [[nodiscard]]
        static core::Result<Image> create(
            std::uint32_t width,
            std::uint32_t height
        );

        [[nodiscard]]
        std::uint32_t width() const noexcept;

        [[nodiscard]]
        std::uint32_t height() const noexcept;

        [[nodiscard]]
        TextureFormat format() const noexcept;

        [[nodiscard]]
        std::size_t pixelCount() const noexcept;

        [[nodiscard]]
        std::size_t dataSize() const noexcept;

        [[nodiscard]]
        std::span<Rgba8> pixels() & noexcept;
        std::span<Rgba8> pixels() && = delete;

        [[nodiscard]]
        std::span<const Rgba8>
            pixels() const & noexcept;
        std::span<const Rgba8>
            pixels() const && = delete;

        [[nodiscard]]
        std::span<const std::byte>
            data() const & noexcept;
        std::span<const std::byte>
            data() const && = delete;

    private:

        Image(
            std::uint32_t width,
            std::uint32_t height,
            std::vector<Rgba8> pixels
        );

        std::uint32_t m_width = 0;
        std::uint32_t m_height = 0;

        std::vector<Rgba8> m_pixels;
    };
}