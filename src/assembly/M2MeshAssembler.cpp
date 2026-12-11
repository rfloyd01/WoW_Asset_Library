#include "wow/assembly/M2MeshAssembler.h"

#include <cstdint>
#include <utility>
#include <vector>

namespace wow::assembly
{
    core::Result<assets::StaticMesh>
        M2MeshAssembler::assemble(
            std::span<const formats::m2::M2Vertex>
            vertices,

            const formats::m2::skin::SkinTopology&
            topology)
    {
        auto validation =
            topology.validateM2VertexReferences(
                vertices.size());

        if (!validation)
        {
            return core::Result<
                assets::StaticMesh>::failure(
                    std::move(validation).error());
        }

        std::vector<assets::MeshVertex> meshVertices;

        meshVertices.reserve(vertices.size());

        for (const auto& vertex : vertices)
        {
            assets::MeshVertex meshVertex;

            meshVertex.position = vertex.position;

            meshVertex.normal = vertex.normal;

            meshVertex.textureCoordinates =
                vertex.textureCoordinates;

            meshVertices.push_back(meshVertex);
        }

        const auto resolvedIndices =
            topology.resolveTriangleIndices();

        std::vector<std::uint32_t> meshIndices;

        meshIndices.reserve(resolvedIndices.size());

        for (const auto index : resolvedIndices)
        {
            meshIndices.push_back(index);
        }

        return assets::StaticMesh::create(
            std::move(meshVertices),
            std::move(meshIndices));
    }
}
