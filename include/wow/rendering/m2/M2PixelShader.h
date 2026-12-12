#pragma once
#include <cstdint>
#include <cstddef>
#include <array>
#include <string_view>

namespace wow::rendering::m2
{
    enum class M2PixelShader : std::uint8_t
    {
#define WOW_M2_SHADER(name, id, ...) name = id,
#include "wow/rendering/m2/M2PixelShaderCatalog.inc"
#undef WOW_M2_SHADER
        Unknown = 255
    };

    namespace detail
    {
        inline constexpr auto pixelShaderIds = std::array{
#define WOW_M2_SHADER(name, id, ...) M2PixelShader::name,
#include "wow/rendering/m2/M2PixelShaderCatalog.inc"
#undef WOW_M2_SHADER
        };
        inline constexpr auto pixelShaderNames = std::array{
#define WOW_M2_SHADER(name, id, ...) std::string_view{#name},
#include "wow/rendering/m2/M2PixelShaderCatalog.inc"
#undef WOW_M2_SHADER
        };
        static_assert([] {
            for (std::size_t i = 0; i < pixelShaderIds.size(); ++i)
                if (static_cast<std::size_t>(pixelShaderIds[i]) != i) return false;
            return pixelShaderIds.size() < 255;
        }());
    }
    inline constexpr std::size_t M2PixelShaderCount = detail::pixelShaderIds.size();

    [[nodiscard]] constexpr bool isKnownPixelShader(M2PixelShader shader) noexcept
    {
        return static_cast<std::size_t>(shader) < M2PixelShaderCount;
    }
}
