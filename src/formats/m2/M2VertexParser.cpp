#include "wow/formats/m2/M2VertexParser.h"

#include <utility>

#include "wow/core/Error.h"

namespace wow::formats::m2
{
    namespace
    {
        math::Vector2 readVector2(
            io::BinaryReader& reader)
        {
            return {
                reader.read<float>().value(),
                reader.read<float>().value()
            };
        }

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

    core::Result<M2Vertex> M2VertexParser::read(
        io::BinaryReader& reader)
    {
        if (reader.remaining() < M2VertexRecordSize)
        {
            return core::Result<M2Vertex>::failure({
                core::ErrorCode::OutOfBounds,
                "Incomplete M2 vertex record.",
                reader.position()
                });
        }

        M2Vertex vertex;

        vertex.position = readVector3(reader);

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

        vertex.normal = readVector3(reader);

        for (auto& uv : vertex.textureCoordinates)
        {
            uv = readVector2(reader);
        }

        return core::Result<M2Vertex>::success(vertex);
    }

    core::Result<std::vector<M2Vertex>>
        M2VertexParser::parse(
            std::span<const std::byte> modelData,
            const M2Array& descriptor)
    {
        const auto dataResult = descriptor.resolve(
            modelData,
            M2VertexRecordSize);

        if (!dataResult)
        {
            return core::Result<
                std::vector<M2Vertex>>::failure(
                    dataResult.error());
        }

        std::vector<M2Vertex> vertices;

        if (descriptor.count > vertices.max_size())
        {
            return core::Result<
                std::vector<M2Vertex>>::failure({
                    core::ErrorCode::InvalidData,
                    "M2 vertex count exceeds vector capacity.",
                    descriptor.offset
                    });
        }

        vertices.reserve(descriptor.count);

        io::BinaryReader reader{ dataResult.value() };

        for (std::uint32_t i = 0;
            i < descriptor.count;
            ++i)
        {
            auto vertexResult = read(reader);

            if (!vertexResult)
            {
                auto error = vertexResult.error();

                if (error.offset)
                {
                    error.offset =
                        static_cast<std::size_t>(
                            descriptor.offset) +
                        error.offset.value();
                }

                return core::Result<
                    std::vector<M2Vertex>>::failure(
                        std::move(error));
            }

            vertices.push_back(
                std::move(vertexResult).value());
        }

        return core::Result<
            std::vector<M2Vertex>>::success(
                std::move(vertices));
    }
}