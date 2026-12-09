#pragma once

#include <concepts>
#include <cstddef>
#include <cstdint>
#include <ranges>
#include <span>
#include <optional>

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
        std::optional<std::size_t> baseOffset = 0;

        [[nodiscard]]
        std::optional<std::size_t> absoluteHeaderOffset() const noexcept
        { return core::absoluteOffset(baseOffset, headerOffset); }

        [[nodiscard]]
        std::optional<std::size_t> absolutePayloadOffset() const noexcept
        { return core::absoluteOffset(baseOffset, payloadOffset); }

        [[nodiscard]]
        BinaryReader reader() const noexcept
        {
            return BinaryReader{ payload, absolutePayloadOffset() };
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
        explicit ChunkReader(std::span<const std::byte> data,
            std::optional<std::size_t> baseOffset = 0) noexcept;

        template<std::ranges::contiguous_range R>
            requires (
        !std::ranges::borrowed_range<R>&&
            std::constructible_from<std::span<const std::byte>, R>
            )
            explicit ChunkReader(R&&, std::optional<std::size_t> = 0) = delete;

        [[nodiscard]]
        core::Result<ChunkView> readNext();

        [[nodiscard]]
        core::Result<ChunkView> peekNext() const;

        [[nodiscard]]
        std::size_t position() const noexcept;

        // Absolute coordinates are absent if the origin or sum is unrepresentable.
        [[nodiscard]]
        std::optional<std::size_t> baseOffset() const noexcept { return m_baseOffset; }

        [[nodiscard]]
        std::optional<std::size_t> absolutePosition() const noexcept
        { return core::absoluteOffset(m_baseOffset, m_position); }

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
        std::optional<std::size_t> m_baseOffset = 0;
    };
}