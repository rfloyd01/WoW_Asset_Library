#include "wow/formats/m2/M2Container.h"

#include "wow/core/Error.h"
#include <utility>

namespace wow::formats::m2
{
    M2Container::M2Container(M2Container&& other) noexcept
    {
        *this = std::move(other);
    }

    M2Container& M2Container::operator=(M2Container&& other) noexcept
    {
        if (this != &other)
        {
            m_type = std::exchange(other.m_type, M2ContainerType::Legacy);
            m_data = std::exchange(other.m_data, {});
            m_modelOffset = std::exchange(other.m_modelOffset, 0);
            m_modelSize = std::exchange(other.m_modelSize, 0);
            m_chunks = std::exchange(other.m_chunks, {});
            m_skinFileIds = std::exchange(other.m_skinFileIds, {});
            m_textureFileIds = std::exchange(other.m_textureFileIds, {});
            m_boneFileIds = std::exchange(other.m_boneFileIds, {});
            m_skeletonFileId = std::exchange(other.m_skeletonFileId, std::nullopt);
            m_animationReferences = std::exchange(other.m_animationReferences, {});
        }
        return *this;
    }

    M2ContainerType M2Container::type() const noexcept
    {
        return m_type;
    }

    std::span<const std::byte>
        M2Container::data() const & noexcept
    {
        return m_data;
    }

    std::size_t M2Container::dataSize() const noexcept
    {
        return m_data.size();
    }

    std::span<const std::byte>
        M2Container::modelData() const & noexcept
    {
        return data().subspan(
            m_modelOffset,
            m_modelSize);
    }

    std::size_t M2Container::modelOffset() const noexcept
    {
        return m_modelOffset;
    }

    std::size_t M2Container::modelSize() const noexcept
    {
        return m_modelSize;
    }

    std::span<const M2Chunk>
        M2Container::chunks() const & noexcept
    {
        return m_chunks;
    }

    core::Result<std::span<const std::byte>>
        M2Container::chunkData(std::size_t index) const &
    {
        if (index >= m_chunks.size())
        {
            return core::Result<
                std::span<const std::byte>>::failure({
                    core::ErrorCode::OutOfBounds,
                    "Requested M2 chunk does not exist.",
                    std::nullopt
                    });
        }

        const auto& chunk = m_chunks[index];

        return core::Result<
            std::span<const std::byte>>::success(
                data().subspan(
                    chunk.payloadOffset,
                    chunk.payloadSize));
    }

    std::span<const std::uint32_t>
        M2Container::skinFileIds() const & noexcept
    {
        return m_skinFileIds;
    }

    std::span<const std::uint32_t>
        M2Container::textureFileIds() const & noexcept
    {
        return m_textureFileIds;
    }

    std::span<const std::uint32_t>
        M2Container::boneFileIds() const & noexcept
    {
        return m_boneFileIds;
    }

    std::optional<std::uint32_t>
        M2Container::skeletonFileId() const noexcept
    {
        return m_skeletonFileId;
    }

    std::span<const M2AnimationReference>
        M2Container::animationReferences() const & noexcept
    {
        return m_animationReferences;
    }
}