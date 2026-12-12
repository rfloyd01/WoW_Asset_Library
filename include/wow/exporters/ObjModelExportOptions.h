#pragma once

#include <string>

#include "wow/formats/obj/ObjWriter.h"

namespace wow::exporters
{
    struct ObjModelExportOptions
    {
        std::string filenameStem;

        formats::obj::ObjWriteOptions geometryOptions{};
    };
}