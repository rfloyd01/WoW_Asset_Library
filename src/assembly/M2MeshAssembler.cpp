#include "wow/assembly/M2MeshAssembler.h"

#include "wow/assembly/M2SectionAssembler.h"
#include "wow/core/Error.h"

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

        const auto lookup = topology.vertexLookup();

        std::vector<std::uint32_t> meshIndices;

        meshIndices.reserve(topology.triangleIndexCount());

        for (const auto index : topology.triangleIndices())
        {
            meshIndices.push_back(lookup[index]);
        }

        return assets::StaticMesh::create(
            std::move(meshVertices),
            std::move(meshIndices));
    }
    core::Result<assets::StaticMesh> M2MeshAssembler::assembleSectioned(
        std::span<const formats::m2::M2Vertex> vertices,
        const formats::m2::skin::SkinTopology& topology,
        std::span<const formats::m2::skin::SkinSubmesh> submeshes)
    {
        using Result = core::Result<assets::StaticMesh>;
        auto mesh = assemble(vertices, topology);
        if (!mesh)
            return Result::failure(withContext(std::move(mesh).error(), "M2 mesh assembly"));
        auto sections = M2SectionAssembler::assemble(mesh.value(), submeshes);
        if (!sections)
            return Result::failure(withContext(std::move(sections).error(), "M2 section assembly"));
        auto result = std::move(mesh).value().withSections(std::move(sections).value());
        if (!result)
            return Result::failure(withContext(std::move(result).error(), "M2 section assembly"));
        return result;
    }
}
