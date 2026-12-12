#pragma once

#include <cstddef>
#include <vector>

#include "wow/formats/obj/ObjMaterial.h"
#include "wow/formats/obj/ObjTextureResource.h"
#include "wow/formats/obj/ObjSectionAssignment.h"

namespace wow::formats::obj
{
    struct ObjMaterialMapping
    {
        std::vector<ObjMaterial> materials;
        std::vector<ObjTextureResource> textures;
        std::vector<ObjSectionAssignment> sectionAssignments;

        [[nodiscard]]
        std::size_t materialCount() const noexcept
        {
            return materials.size();
        }

        [[nodiscard]]
        std::size_t textureCount() const noexcept
        {
            return textures.size();
        }

        [[nodiscard]]
        std::size_t sectionAssignmentCount()
            const noexcept
        {
            return sectionAssignments.size();
        }

        [[nodiscard]]
        bool empty() const noexcept
        {
            return materials.empty() &&
                textures.empty() &&
                sectionAssignments.empty();
        }

        bool operator==(const ObjMaterialMapping&) const = default;
    };
}