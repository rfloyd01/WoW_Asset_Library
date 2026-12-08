#include "wow/formats/skin/SkinHeaderParser.h"

#include <array>
#include <string>
#include <utility>

#include "wow/core/Error.h"
#include "wow/io/BinaryReader.h"

namespace wow::formats::skin
{
    namespace
    {
        m2::M2Array readArray(
            io::BinaryReader& reader)
        {
            return m2::M2Array::read(reader).value();
        }

        core::Result<void> validateArray(
            const m2::M2Array& array,
            std::span<const std::byte> data,
            std::size_t elementSize,
            const char* name)
        {
            if (!array.empty() &&
                array.offset < SkinHeaderSize)
            {
                return core::Result<void>::failure({
                    core::ErrorCode::InvalidData,
                    std::string{
                        "SKIN array overlaps header: "
                    } + name + ".",
                    array.offset
                    });
            }

            const auto result =
                array.resolve(data, elementSize);

            if (!result)
            {
                auto error = result.error();

                error.message =
                    std::string{ "Invalid SKIN array " } +
                    name + ": " + error.message;

                return core::Result<void>::failure(
                    std::move(error));
            }

            return core::Result<void>::success();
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

        header.boneCount =
            reader.read<std::uint32_t>().value();

        header.shadowBatches = readArray(reader);

        if (reader.position() != SkinHeaderSize)
        {
            return core::Result<SkinHeader>::failure({
                core::ErrorCode::InvalidData,
                "Unexpected SKIN header size.",
                reader.position()
                });
        }

        struct ArrayInfo
        {
            const m2::M2Array& array;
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
            const auto result = validateArray(
                info.array,
                data,
                info.elementSize,
                info.name);

            if (!result)
            {
                return core::Result<SkinHeader>::failure(
                    result.error());
            }
        }

        return core::Result<SkinHeader>::success(
            std::move(header));
    }
}