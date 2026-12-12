#pragma once
#include "wow/rendering/m2/M2VertexShader.h"
#include "wow/rendering/m2/M2PixelShader.h"

namespace wow::rendering::m2
{
    [[nodiscard]] constexpr std::string_view vertexShaderName(M2VertexShader shader) noexcept
    {
        return isKnownVertexShader(shader) ? detail::vertexShaderNames[static_cast<std::size_t>(shader)] : "Unknown";
    }
    [[nodiscard]] constexpr std::string_view pixelShaderName(M2PixelShader shader) noexcept
    {
        return isKnownPixelShader(shader) ? detail::pixelShaderNames[static_cast<std::size_t>(shader)] : "Unknown";
    }
}
