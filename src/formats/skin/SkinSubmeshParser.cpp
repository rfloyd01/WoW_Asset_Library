#include "wow/formats/skin/SkinSubmeshParser.h"

#include <utility>
#include "wow/io/ArrayParser.h"

#include "wow/core/Error.h"
#include "wow/formats/skin/SkinHeader.h"

namespace wow::formats::skin
{
    namespace
    {
        math::Vector3 readVector3(
            io::BinaryReader& reader)
        {
            return {
                reader.read<float>().value(),
                reader.read<float>().value(),
                reader.read<float>().value()
            };
        }
    }

    core::Result<SkinSubmesh>
        SkinSubmeshParser::read(
            io::BinaryReader& reader)
    {
        if (reader.remaining() < SkinSubmeshRecordSize)
        {
            return core::Result<SkinSubmesh>::failure({
                core::ErrorCode::OutOfBounds,
                "Incomplete SKIN submesh record.",
                reader.absolutePosition()
                });
        }

        SkinSubmesh submesh;

        submesh.submeshId =
            reader.read<std::uint16_t>().value();

        submesh.level =
            reader.read<std::uint16_t>().value();

        submesh.vertexStart =
            reader.read<std::uint16_t>().value();

        submesh.vertexCount =
            reader.read<std::uint16_t>().value();

        submesh.triangleStart =
            reader.read<std::uint16_t>().value();

        submesh.triangleCount =
            reader.read<std::uint16_t>().value();

        submesh.boneCount =
            reader.read<std::uint16_t>().value();

        submesh.boneStart =
            reader.read<std::uint16_t>().value();

        submesh.boneInfluences =
            reader.read<std::uint16_t>().value();

        submesh.centerBoneIndex =
            reader.read<std::uint16_t>().value();

        submesh.centerPosition =
            readVector3(reader);

        submesh.sortCenterPosition =
            readVector3(reader);

        submesh.sortRadius =
            reader.read<float>().value();

        return core::Result<SkinSubmesh>::success(
            submesh);
    }

    core::Result<std::vector<SkinSubmesh>>
        SkinSubmeshParser::parse(
            std::span<const std::byte> data,
            const io::ArrayDescriptor& descriptor)
    {
        return io::parseArray<SkinSubmesh>(
            data, descriptor, SkinSubmeshRecordSize,
            "SKIN submesh count exceeds vector capacity.",
            [](io::BinaryReader& reader) { return read(reader); });
    }
}
