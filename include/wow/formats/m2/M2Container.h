#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

#include "wow/core/Result.h"
#include "wow/io/FourCC.h"

namespace wow::formats::m2
{
    class M2ContainerParser;

    enum class M2ContainerType : std::uint8_t
    {
        Legacy,
        Chunked
    };

    struct M2Chunk
    {
        io::FourCC id;

        std::size_t headerOffset = 0;
        std::size_t payloadOffset = 0;
        std::size_t payloadSize = 0;
    };

    struct M2AnimationReference
    {
        std::uint16_t animationId = 0;
        std::uint16_t variationId = 0;
        std::uint32_t fileDataId = 0;

        constexpr bool operator==(
            const M2AnimationReference&) const noexcept = default;
    };

    class M2Container
    {
    public:
        M2Container(const M2Container&) = delete;
        M2Container& operator=(const M2Container&) = delete;
        M2Container(M2Container&& other) noexcept;
        M2Container& operator=(M2Container&& other) noexcept;

        // Borrowed views require live, unchanged owned storage.
        // A moved-from container is empty and is not a parsed model.

        [[nodiscard]]
        M2ContainerType type() const noexcept;

        [[nodiscard]]
        std::span<const std::byte> data() const & noexcept;
        std::span<const std::byte> data() const && = delete;

        [[nodiscard]]
        std::size_t dataSize() const noexcept;

        [[nodiscard]]
        std::span<const std::byte> modelData() const & noexcept;
        std::span<const std::byte> modelData() const && = delete;

        [[nodiscard]]
        std::size_t modelOffset() const noexcept;

        [[nodiscard]]
        std::size_t modelSize() const noexcept;

        [[nodiscard]]
        std::span<const M2Chunk> chunks() const & noexcept;
        std::span<const M2Chunk> chunks() const && = delete;

        [[nodiscard]]
        core::Result<std::span<const std::byte>>
            chunkData(std::size_t index) const &;
        core::Result<std::span<const std::byte>>
            chunkData(std::size_t index) const && = delete;

        [[nodiscard]]
        std::span<const std::uint32_t>
            skinFileIds() const & noexcept;
        std::span<const std::uint32_t>
            skinFileIds() const && = delete;

        [[nodiscard]]
        std::span<const std::uint32_t>
            textureFileIds() const & noexcept;
        std::span<const std::uint32_t>
            textureFileIds() const && = delete;

        [[nodiscard]]
        std::span<const std::uint32_t>
            boneFileIds() const & noexcept;
        std::span<const std::uint32_t>
            boneFileIds() const && = delete;

        [[nodiscard]]
        std::optional<std::uint32_t>
            skeletonFileId() const noexcept;

        [[nodiscard]]
        std::span<const M2AnimationReference>
            animationReferences() const & noexcept;
        std::span<const M2AnimationReference>
            animationReferences() const && = delete;

    private:
        friend class M2ContainerParser;

        M2Container() = default;

        M2ContainerType m_type =
            M2ContainerType::Legacy;

        std::vector<std::byte> m_data;

        std::size_t m_modelOffset = 0;
        std::size_t m_modelSize = 0;

        std::vector<M2Chunk> m_chunks;

        std::vector<std::uint32_t> m_skinFileIds;
        std::vector<std::uint32_t> m_textureFileIds;
        std::vector<std::uint32_t> m_boneFileIds;

        std::optional<std::uint32_t> m_skeletonFileId;

        std::vector<M2AnimationReference>
            m_animationReferences;
    };

    class M2ContainerParser
    {
    public:
        [[nodiscard]]
        static core::Result<M2Container> parse(
            std::span<const std::byte> data);

        // Consumes the supplied buffer (pass an rvalue to avoid copying).
        [[nodiscard]]
        static core::Result<M2Container> parseOwned(
            std::vector<std::byte> data);

    private:
        // Parses metadata only; callers attach storage before returning.
        static core::Result<M2Container> parseMetadata(
            std::span<const std::byte> data);
    };
}
