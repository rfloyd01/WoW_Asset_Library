#pragma once

#include <cstdint>
#include <span>
#include "wow/formats/m2/M2NativeData.h"
#include "wow/formats/m2/skin/SkinNativeData.h"

namespace wow::assembly
{
    // Borrowed for synchronous assembly; owners must outlive the call.
    struct M2ModelAssemblyInput
    {
        const formats::m2::M2NativeData& model;
        const formats::m2::skin::SkinNativeData& skin;
        std::span<const std::uint32_t> textureFileIds;
    };
}
