#pragma once

#include <wow/core/Result.h>

#include <algorithm>
#include <array>
#include <bit>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <ranges>
#include <span>
#include <optional>
#include <type_traits>

namespace wow::io
{
    template<typename T>
    concept BinaryPrimitive =
        std::is_same_v<T, std::uint8_t> ||
        std::is_same_v<T, std::uint16_t> ||
        std::is_same_v<T, std::uint32_t> ||
        std::is_same_v<T, std::uint64_t> ||
        std::is_same_v<T, std::int8_t> ||
        std::is_same_v<T, std::int16_t> ||
        std::is_same_v<T, std::int32_t> ||
        std::is_same_v<T, std::int64_t> ||
        std::is_same_v<T, float> ||
        std::is_same_v<T, double>;

    // Non-owning reader over contiguous binary storage.
    // The underlying storage must remain valid for the lifetime
    // of the reader and any borrowed views or subreaders.
    //
    // Copies share the underlying storage but maintain
    // independent cursor positions.
    class BinaryReader
    {
    public:

        explicit BinaryReader(std::span<const std::byte> data,
            std::optional<std::size_t> baseOffset = 0) noexcept;

        template<std::ranges::contiguous_range R>
            requires (
        !std::ranges::borrowed_range<R>&&
            std::constructible_from<std::span<const std::byte>, R>
            )
            explicit BinaryReader(R&&, std::optional<std::size_t> = 0) = delete;

        template<BinaryPrimitive T>
        [[nodiscard]]
        core::Result<T> read();

        template<BinaryPrimitive T>
        [[nodiscard]]
        core::Result<T> readAt(
            std::size_t offset
        ) const;

        [[nodiscard]]
        core::Result<std::span<const std::byte>>
            readBytes(std::size_t count);

        [[nodiscard]]
        core::Result<std::span<const std::byte>>
            readBytesAt(
                std::size_t offset,
                std::size_t count
            ) const;

        [[nodiscard]]
        core::Result<void> seek(std::size_t offset);

        [[nodiscard]]
        core::Result<void> skip(std::size_t count);

        [[nodiscard]]
        core::Result<BinaryReader> subReader(
            std::size_t offset,
            std::size_t count
        ) const;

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

    private:

        [[nodiscard]]
        bool contains(std::size_t offset, std::size_t count) const noexcept;

        std::span<const std::byte> m_data;
        std::size_t m_position = 0;
        std::optional<std::size_t> m_baseOffset = 0;
    };

    // Template implementations

    template<BinaryPrimitive T>
    core::Result<T> BinaryReader::read()
    {
        auto result = readAt<T>(m_position);

        if (result)
        {
            m_position += sizeof(T);
        }

        return result;
    }

    template<BinaryPrimitive T>
    core::Result<T> BinaryReader::readAt(
        std::size_t offset
    ) const
    {
        if (!contains(offset, sizeof(T)))
        {
            return core::Result<T>::failure(
                core::Error{
                    core::ErrorCode::OutOfBounds,
                    "Primitive read exceeds binary data.",
                    core::absoluteOffset(m_baseOffset, offset)
                }
            );
        }

        static_assert(
            std::endian::native == std::endian::little ||
            std::endian::native == std::endian::big,
            "Unsupported host byte order."
            );

        T value{};

        if constexpr (
            std::endian::native == std::endian::little
            )
        {
            std::memcpy(
                &value,
                m_data.data() + offset,
                sizeof(T)
            );
        }
        else
        {
            std::array<std::byte, sizeof(T)> bytes{};

            std::memcpy(
                bytes.data(),
                m_data.data() + offset,
                sizeof(T)
            );

            std::reverse(bytes.begin(), bytes.end());

            std::memcpy(
                &value,
                bytes.data(),
                sizeof(T)
            );
        }

        return core::Result<T>::success(value);
    }
}