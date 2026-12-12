#pragma once

#include <string>

#include "wow/assets/TextureReference.h"

namespace wow::formats::obj
{
    struct ObjTextureResource
    {
        assets::TextureReference reference;

        std::string relativePath;

        bool operator==(const ObjTextureResource&) const = default;
    };
}