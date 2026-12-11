#include "wow/formats/m2/M2Container.h"

#include "wow/core/Error.h"
#include <utility>

#include <cstdint>
#include <optional>
#include <vector>
#include "wow/io/BinaryReader.h"
#include "wow/io/ChunkReader.h"
#include "wow/io/FourCC.h"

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

namespace wow::formats::m2
{
    namespace
    {
        constexpr io::FourCC Md20Magic{ "MD20" };
        constexpr io::FourCC Md21Magic{ "MD21" };

        constexpr io::FourCC SfidMagic{ "SFID" };
        constexpr io::FourCC TxidMagic{ "TXID" };
        constexpr io::FourCC BfidMagic{ "BFID" };
        constexpr io::FourCC SkidMagic{ "SKID" };
        constexpr io::FourCC AfidMagic{ "AFID" };

        constexpr std::size_t MinimumModelSize = 8;
        constexpr std::size_t FileIdSize = 4;
        constexpr std::size_t AnimationReferenceSize = 8;

        core::Result<void> validateModelData(
            std::span<const std::byte> data,
            std::size_t fileOffset)
        {
            if (data.size() < MinimumModelSize)
            {
                return core::Result<void>::failure({
                    core::ErrorCode::OutOfBounds,
                    "Incomplete MD20 model prefix.",
                    fileOffset
                    });
            }

            const io::BinaryReader reader{ data };

            const io::FourCC magic{
                reader.readAt<std::uint32_t>(0).value()
            };

            if (magic != Md20Magic)
            {
                return core::Result<void>::failure({
                    core::ErrorCode::InvalidMagic,
                    "Expected MD20 model signature.",
                    fileOffset
                    });
            }

            return core::Result<void>::success();
        }

        core::Result<void> readFileIds(
            const io::ChunkView& chunk,
            std::vector<std::uint32_t>& destination)
        {
            if (chunk.payload.size() % FileIdSize != 0)
            {
                return core::Result<void>::failure({
                    core::ErrorCode::InvalidData,
                    "Invalid FileDataID array size in " +
                        chunk.id.toString() + ".",
                    chunk.payloadOffset
                    });
            }

            auto reader = chunk.reader();

            destination.reserve(
                chunk.payload.size() / FileIdSize);

            while (!reader.eof())
            {
                destination.push_back(
                    reader.read<std::uint32_t>().value());
            }

            return core::Result<void>::success();
        }

        core::Result<void> readAnimationReferences(
            const io::ChunkView& chunk,
            std::vector<M2AnimationReference>& destination)
        {
            if (chunk.payload.size() %
                AnimationReferenceSize != 0)
            {
                return core::Result<void>::failure({
                    core::ErrorCode::InvalidData,
                    "Invalid AFID record array size.",
                    chunk.payloadOffset
                    });
            }

            auto reader = chunk.reader();

            destination.reserve(
                chunk.payload.size() /
                AnimationReferenceSize);

            while (!reader.eof())
            {
                M2AnimationReference reference;

                reference.animationId =
                    reader.read<std::uint16_t>().value();

                reference.variationId =
                    reader.read<std::uint16_t>().value();

                reference.fileDataId =
                    reader.read<std::uint32_t>().value();

                destination.push_back(reference);
            }

            return core::Result<void>::success();
        }

    }

    core::Result<M2Container> M2ContainerParser::parse(
        std::span<const std::byte> data)
    {
        auto result = parseMetadata(data);
        if (result)
        {
            result.value().m_data.assign(data.begin(), data.end());
        }
        return result;
    }

    core::Result<M2Container> M2ContainerParser::parseOwned(
        std::vector<std::byte> data)
    {
        auto result = parseMetadata(data);
        if (result)
        {
            result.value().m_data = std::move(data);
        }
        return result;
    }

    core::Result<M2Container> M2ContainerParser::parseMetadata(
        std::span<const std::byte> data)
    {
        const io::BinaryReader reader{ data };

        auto magicResult =
            reader.readAt<std::uint32_t>(0);

        if (!magicResult)
        {
            return core::Result<M2Container>::failure(
                std::move(magicResult).error());
        }

        const io::FourCC magic{ magicResult.value() };

        M2Container container;

        if (magic == Md20Magic)
        {
            auto validation =
                validateModelData(data, 0);

            if (!validation)
            {
                return core::Result<M2Container>::failure(
                    std::move(validation).error());
            }

            container.m_type = M2ContainerType::Legacy;

            container.m_modelOffset = 0;
            container.m_modelSize = data.size();


            return core::Result<M2Container>::success(
                std::move(container));
        }

        if (magic != Md21Magic)
        {
            return core::Result<M2Container>::failure({
                core::ErrorCode::InvalidMagic,
                "Unrecognized M2 container signature.",
                0
                });
        }

        container.m_type = M2ContainerType::Chunked;

        io::ChunkReader chunkReader{ data };

        bool foundModel = false;
        bool foundSkinIds = false;
        bool foundTextureIds = false;
        bool foundBoneIds = false;
        bool foundSkeletonId = false;
        bool foundAnimationIds = false;

        while (!chunkReader.eof())
        {
            auto chunkResult =
                chunkReader.readNext();

            if (!chunkResult)
            {
                return core::Result<M2Container>::failure(
                    std::move(chunkResult).error());
            }

            const auto& chunk = chunkResult.value();

            container.m_chunks.push_back({
                chunk.id,
                chunk.headerOffset,
                chunk.payloadOffset,
                chunk.payload.size()
                });

            const auto duplicateError = [&chunk]()
                {
                    return core::Result<M2Container>::failure({
                        core::ErrorCode::InvalidData,
                        "Duplicate M2 chunk: " +
                            chunk.id.toString() + ".",
                        chunk.headerOffset
                        });
                };

            switch (chunk.id.value())
            {
            case Md21Magic.value():
            {
                if (foundModel)
                {
                    return duplicateError();
                }

                auto validation =
                    validateModelData(
                        chunk.payload,
                        chunk.payloadOffset);

                if (!validation)
                {
                    return core::Result<M2Container>::failure(
                        std::move(validation).error());
                }

                container.m_modelOffset =
                    chunk.payloadOffset;

                container.m_modelSize =
                    chunk.payload.size();

                foundModel = true;
                break;
            }

            case SfidMagic.value():
            {
                if (foundSkinIds)
                {
                    return duplicateError();
                }

                auto result = readFileIds(
                    chunk,
                    container.m_skinFileIds);

                if (!result)
                {
                    return core::Result<M2Container>::failure(
                        std::move(result).error());
                }

                foundSkinIds = true;
                break;
            }

            case TxidMagic.value():
            {
                if (foundTextureIds)
                {
                    return duplicateError();
                }

                auto result = readFileIds(
                    chunk,
                    container.m_textureFileIds);

                if (!result)
                {
                    return core::Result<M2Container>::failure(
                        std::move(result).error());
                }

                foundTextureIds = true;
                break;
            }

            case BfidMagic.value():
            {
                if (foundBoneIds)
                {
                    return duplicateError();
                }

                auto result = readFileIds(
                    chunk,
                    container.m_boneFileIds);

                if (!result)
                {
                    return core::Result<M2Container>::failure(
                        std::move(result).error());
                }

                foundBoneIds = true;
                break;
            }

            case SkidMagic.value():
            {
                if (foundSkeletonId)
                {
                    return duplicateError();
                }

                if (chunk.payload.size() != FileIdSize)
                {
                    return core::Result<M2Container>::failure({
                        core::ErrorCode::InvalidData,
                        "SKID must contain one FileDataID.",
                        chunk.payloadOffset
                        });
                }

                auto payloadReader = chunk.reader();

                container.m_skeletonFileId =
                    payloadReader.read<std::uint32_t>().value();

                foundSkeletonId = true;
                break;
            }

            case AfidMagic.value():
            {
                if (foundAnimationIds)
                {
                    return duplicateError();
                }

                auto result =
                    readAnimationReferences(
                        chunk,
                        container.m_animationReferences);

                if (!result)
                {
                    return core::Result<M2Container>::failure(
                        std::move(result).error());
                }

                foundAnimationIds = true;
                break;
            }

            default:
                // Unknown chunks are preserved through
                // their descriptors and the owned buffer.
                break;
            }
        }

        if (!foundModel)
        {
            return core::Result<M2Container>::failure({
                core::ErrorCode::InvalidData,
                "M2 container is missing its MD21 chunk.",
                std::nullopt
                });
        }


        return core::Result<M2Container>::success(
            std::move(container));
    }
}