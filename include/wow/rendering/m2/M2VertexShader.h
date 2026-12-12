#pragma once
#include <cstdint>
#include <cstddef>
#include <array>
#include <string_view>

namespace wow::rendering::m2
{
    enum class M2VertexShader : std::uint8_t
    {
#define WOW_M2_SHADER(name, id, ...) name = id,
#include "wow/rendering/m2/M2VertexShaderCatalog.inc"
#undef WOW_M2_SHADER
        Unknown = 255
    };

    namespace detail
    {
        inline constexpr auto vertexShaderIds = std::array{
#define WOW_M2_SHADER(name, id, ...) M2VertexShader::name,
#include "wow/rendering/m2/M2VertexShaderCatalog.inc"
#undef WOW_M2_SHADER
        };
        inline constexpr auto vertexShaderNames = std::array{
#define WOW_M2_SHADER(name, id, ...) std::string_view{#name},
#include "wow/rendering/m2/M2VertexShaderCatalog.inc"
#undef WOW_M2_SHADER
        };
        static_assert([] {
            for (std::size_t i = 0; i < vertexShaderIds.size(); ++i)
                if (static_cast<std::size_t>(vertexShaderIds[i]) != i) return false;
            return vertexShaderIds.size() < 255;
        }());
    }
    inline constexpr std::size_t M2VertexShaderCount = detail::vertexShaderIds.size();

    [[nodiscard]] constexpr bool isKnownVertexShader(M2VertexShader shader) noexcept
    {
        return static_cast<std::size_t>(shader) < M2VertexShaderCount;
    }
}
