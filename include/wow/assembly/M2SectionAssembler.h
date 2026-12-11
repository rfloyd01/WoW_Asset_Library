#pragma once

#include <span>
#include <vector>

#include "wow/core/Result.h"
#include "wow/assets/MeshSection.h"
#include "wow/assets/StaticMesh.h"
#include "wow/formats/m2/skin/SkinSubmesh.h"

namespace wow::assembly
{
    class M2SectionAssembler
    {
    public:
        [[nodiscard]]
        static core::Result<
            std::vector<assets::MeshSection>>
            assemble(
                const assets::StaticMesh& mesh,
                std::span<const formats::m2::skin::SkinSubmesh>
                submeshes);
    };
}
