#pragma once

#include <cstddef>
#include <cstdint>

namespace wow::formats::obj
{
    struct ObjSectionAssignment
    {
        std::uint32_t sectionIndex = 0;
        std::size_t materialIndex = 0;

        bool operator==(const ObjSectionAssignment&) const = default;
    };
}