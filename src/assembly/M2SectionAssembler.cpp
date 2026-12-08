#include "wow/assembly/M2SectionAssembler.h"

#include <cstdint>
#include <string>
#include <utility>

#include "wow/core/Error.h"

namespace wow::assembly
{
    namespace
    {
        core::Result<assets::MeshSection> assembleSection(
            const formats::skin::SkinSubmesh& submesh,
            std::size_t sectionIndex,
            std::size_t totalIndexCount)
        {
            if (submesh.level != 0)
            {
                return core::Result<
                    assets::MeshSection>::failure(
                        {
                            core::ErrorCode::UnsupportedFormat,

                            "Unsupported nonzero SKIN submesh "
                            "level in section " +
                            std::to_string(sectionIndex),

                            std::nullopt
                        });
            }

            const assets::MeshSection section
            {
                .firstIndex = submesh.triangleStart,
                .indexCount = submesh.triangleCount
            };

            if (!section.isTriangleAligned())
            {
                return core::Result<
                    assets::MeshSection>::failure(
                        {
                            core::ErrorCode::InvalidData,

                            "Mesh section " +
                            std::to_string(sectionIndex) +
                            " is not triangle-aligned",

                            std::nullopt
                        });
            }

            if (!section.isWithin(totalIndexCount))
            {
                return core::Result<
                    assets::MeshSection>::failure(
                        {
                            core::ErrorCode::OutOfBounds,

                            "Mesh section " +
                            std::to_string(sectionIndex) +
                            " exceeds the mesh index buffer",

                            std::nullopt
                        });
            }

            return core::Result<
                assets::MeshSection>::success(section);
        }
    }

    core::Result<std::vector<assets::MeshSection>>
        M2SectionAssembler::assemble(
            const assets::StaticMesh& mesh,
            std::span<const formats::skin::SkinSubmesh>
            submeshes)
    {
        std::vector<assets::MeshSection> sections;

        if (submeshes.size() > sections.max_size())
        {
            return core::Result<
                std::vector<assets::MeshSection>>::failure(
                    {
                        core::ErrorCode::InvalidData,
                        "Mesh section count exceeds capacity",
                        std::nullopt
                    });
        }

        sections.reserve(submeshes.size());

        for (std::size_t i = 0; i < submeshes.size(); ++i)
        {
            auto result = assembleSection(
                submeshes[i],
                i,
                mesh.indexCount());

            if (!result)
            {
                return core::Result<
                    std::vector<assets::MeshSection>>::failure(
                        result.error());
            }

            sections.push_back(result.value());
        }

        return core::Result<
            std::vector<assets::MeshSection>>::success(
                std::move(sections));
    }
}