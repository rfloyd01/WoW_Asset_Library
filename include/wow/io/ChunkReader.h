#pragma once

#include <concepts>
#include <cstddef>
#include <cstdint>
#include <ranges>
#include <span>

#include "wow/core/Result.h"
#include "wow/io/BinaryReader.h"
#include "wow/io/FourCC.h"

namespace wow::io
{
    inline constexpr std::size_t ChunkHeaderSize = 8;

    // Non-owning view of a chunk within binary storage.
    // The view and any readers created from it borrow directly
    // from the underlying storage, not from the originating
    // ChunkReader.
    //
    // The underlying storage must remain valid while the
    // payload or any derived reader is being used.
    struct ChunkView
    {
        FourCC id;

        std::uint32_t size = 0;

        std::size_t headerOffset = 0;
        std::size_t payloadOffset = 0;

        std::span<const std::byte> payload;

        [[nodiscard]]
        BinaryReader reader() const noexcept
        {
            return BinaryReader{ payload };
        }
    };

    // Non-owning reader over contiguous binary storage.
    // The underlying storage must remain valid for the lifetime
    // of the reader and any returned chunk views.
    //
    // Copies share the underlying storage but maintain
    // independent cursor positions.
    class ChunkReader
    {
    public:
        explicit ChunkReader(std::span<const std::byte> data) noexcept;

        template<std::ranges::contiguous_range R>
            requires (
        !std::ranges::borrowed_range<R>&&
            std::constructible_from<std::span<const std::byte>, R>
            )
            explicit ChunkReader(R&&) = delete;

        [[nodiscard]]
        core::Result<ChunkView> readNext();

        [[nodiscard]]
        core::Result<ChunkView> peekNext() const;

        [[nodiscard]]
        std::size_t position() const noexcept;

        [[nodiscard]]
        std::size_t size() const noexcept;

        [[nodiscard]]
        std::size_t remaining() const noexcept;

        [[nodiscard]]
        bool eof() const noexcept;

        void reset() noexcept;

    private:
        std::span<const std::byte> m_data;
        std::size_t m_position = 0;
    };
}