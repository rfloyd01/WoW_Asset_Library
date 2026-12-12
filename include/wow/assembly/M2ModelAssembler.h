#pragma once

#include "wow/core/Result.h"
#include "wow/assembly/M2ModelAssemblyInput.h"
#include "wow/assembly/ResolvedM2Model.h"

namespace wow::assembly
{
    class M2ModelAssembler
    {
    public:
        [[nodiscard]]
        static core::Result<ResolvedM2Model> assemble(
            const M2ModelAssemblyInput& input);
        // Reconstruct the same common asset without retaining native diagnostics.
        [[nodiscard]]
        static core::Result<assets::ModelAsset> assembleAsset(
            const M2ModelAssemblyInput& input);
    };
}