#include "wow/io/ArrayValidation.h"
#include "wow/formats/m2/skin/SkinHeader.h"

#include <array>
#include <string>
#include <utility>

#include "wow/core/Error.h"
#include "wow/io/BinaryReader.h"

namespace wow::formats::m2::skin
{
    namespace
    {
        io::ArrayDescriptor readArray(
            io::BinaryReader& reader)
        {
            return io::ArrayDescriptor::read(reader).value();
        }

        core::Result<void> validateArray(
            const io::ArrayDescriptor& array,
            std::span<const std::byte> data,
            std::size_t elementSize,
            const char* name)
        {
            return io::validateArray(array, data, elementSize, SkinHeaderSize,
                std::string{"SKIN array overlaps header: "} + name + ".",
                std::string{"Invalid SKIN array "} + name);
        }
    }

    core::Result<SkinHeader> SkinHeaderParser::parse(
        std::span<const std::byte> data)
    {
        if (data.size() < sizeof(std::uint32_t))
        {
            return core::Result<SkinHeader>::failure({
                core::ErrorCode::OutOfBounds,
                "Incomplete SKIN magic.",
                data.size()
                });
        }

        io::BinaryReader reader{ data };

        SkinHeader header;

        header.magic = io::FourCC{
            reader.read<std::uint32_t>().value()
        };

        if (header.magic != SkinHeaderMagic)
        {
            return core::Result<SkinHeader>::failure({
                core::ErrorCode::InvalidMagic,
                "Invalid SKIN magic.",
                0
                });
        }

        if (data.size() < SkinHeaderSize)
        {
            return core::Result<SkinHeader>::failure({
                core::ErrorCode::OutOfBounds,
                "Incomplete SKIN header.",
                data.size()
                });
        }

        header.vertexLookup = readArray(reader);
        header.triangleIndices = readArray(reader);
        header.boneIndices = readArray(reader);
        header.submeshes = readArray(reader);
        header.textureUnits = readArray(reader);
        header.boneCount = reader.read<std::uint32_t>().value();
        header.shadowBatches = readArray(reader);

        if (reader.position() != SkinHeaderSize)
        {
            return core::Result<SkinHeader>::failure({
                core::ErrorCode::InvalidData,
                "Unexpected SKIN header size.",
                reader.absolutePosition()
                });
        }

        struct ArrayInfo
        {
            const io::ArrayDescriptor& array;
            std::size_t elementSize;
            const char* name;
        };

        const std::array arrays{
            ArrayInfo{
                header.vertexLookup,
                SkinVertexLookupRecordSize,
                "vertex lookup"
            },
            ArrayInfo{
                header.triangleIndices,
                SkinTriangleIndexRecordSize,
                "triangle indices"
            },
            ArrayInfo{
                header.boneIndices,
                SkinBoneIndexRecordSize,
                "bone indices"
            },
            ArrayInfo{
                header.submeshes,
                SkinSubmeshRecordSize,
                "submeshes"
            },
            ArrayInfo{
                header.textureUnits,
                SkinTextureUnitRecordSize,
                "texture units"
            },
            ArrayInfo{
                header.shadowBatches,
                1,
                "shadow batches"
            }
        };

        for (const auto& info : arrays)
        {
            auto result = validateArray(
                info.array,
                data,
                info.elementSize,
                info.name);

            if (!result)
            {
                return core::Result<SkinHeader>::failure(
                    std::move(result).error());
            }
        }

        return core::Result<SkinHeader>::success(
            std::move(header));
    }
}
