#include "wow/formats/m2/M2Container.h"

#include "wow/core/Error.h"

namespace wow::formats::m2
{
    M2ContainerType M2Container::type() const noexcept
    {
        return m_type;
    }

    std::span<const std::byte>
        M2Container::data() const noexcept
    {
        return m_data;
    }

    std::size_t M2Container::dataSize() const noexcept
    {
        return m_data.size();
    }

    std::span<const std::byte>
        M2Container::modelData() const noexcept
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
        M2Container::chunks() const noexcept
    {
        return m_chunks;
    }

    core::Result<std::span<const std::byte>>
        M2Container::chunkData(std::size_t index) const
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
        M2Container::skinFileIds() const noexcept
    {
        return m_skinFileIds;
    }

    std::span<const std::uint32_t>
        M2Container::textureFileIds() const noexcept
    {
        return m_textureFileIds;
    }

    std::span<const std::uint32_t>
        M2Container::boneFileIds() const noexcept
    {
        return m_boneFileIds;
    }

    std::optional<std::uint32_t>
        M2Container::skeletonFileId() const noexcept
    {
        return m_skeletonFileId;
    }

    std::span<const M2AnimationReference>
        M2Container::animationReferences() const noexcept
    {
        return m_animationReferences;
    }
}