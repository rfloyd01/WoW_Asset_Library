#pragma once

#include <cstddef>
#include <cstdint>

namespace wow::formats::obj
{
    enum class ObjCoordinateSystem : std::uint8_t
    {
        Native,
        YUp
    };

    struct ObjWriteOptions
    {
        ObjCoordinateSystem coordinateSystem =
            ObjCoordinateSystem::YUp;

        std::size_t uvChannel = 0;

        bool flipV = true;
    };
}
