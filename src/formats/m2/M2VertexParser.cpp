#include "wow/formats/m2/M2VertexParser.h"

#include <utility>
#include "wow/io/ArrayParser.h"

#include "wow/core/Error.h"
#include "wow/io/BinaryMathReader.h"

namespace wow::formats::m2
{
    core::Result<M2Vertex> M2VertexParser::read(
        io::BinaryReader& reader)
    {
        if (reader.remaining() < M2VertexRecordSize)
        {
            return core::Result<M2Vertex>::failure({
                core::ErrorCode::OutOfBounds,
                "Incomplete M2 vertex record.",
                reader.absolutePosition()
                });
        }

        M2Vertex vertex;

        vertex.position = io::readVector3(reader).value();

        for (auto& weight : vertex.boneWeights)
        {
            weight =
                reader.read<std::uint8_t>().value();
        }

        for (auto& index : vertex.boneIndices)
        {
            index =
                reader.read<std::uint8_t>().value();
        }

        vertex.normal = io::readVector3(reader).value();

        for (auto& uv : vertex.textureCoordinates)
        {
            uv = io::readVector2(reader).value();
        }

        return core::Result<M2Vertex>::success(vertex);
    }

    core::Result<std::vector<M2Vertex>>
        M2VertexParser::parse(
            std::span<const std::byte> modelData,
            const io::ArrayDescriptor& descriptor)
    {
        return io::parseArray<M2Vertex>(
            modelData, descriptor, M2VertexRecordSize,
            "M2 vertex count exceeds vector capacity.",
            [](io::BinaryReader& reader) { return read(reader); });
    }
}
