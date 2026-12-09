#pragma once

#include <cstddef>
#include <span>
#include <vector>

#include "wow/core/Result.h"
#include "wow/formats/m2/M2Container.h"

namespace wow::formats::m2
{
    class M2ContainerParser
    {
    public:
        [[nodiscard]]
        static core::Result<M2Container> parse(
            std::span<const std::byte> data);

        // Consumes the supplied buffer (pass an rvalue to avoid copying).
        [[nodiscard]]
        static core::Result<M2Container> parseOwned(
            std::vector<std::byte> data);

    private:
        // Parses metadata only; callers attach storage before returning.
        static core::Result<M2Container> parseMetadata(
            std::span<const std::byte> data);
    };
}