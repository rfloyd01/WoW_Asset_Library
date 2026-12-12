#pragma once
#include "wow/core/Result.h"
#include "wow/assembly/ResolvedM2Model.h"

namespace wow::tools
{
    // Inspector-only native rendering consistency check.
    // Not required for common-only export.
    class NativeObjExportDiagnostics
    {
    public:
        [[nodiscard]] static core::Result<void> validate(const assembly::ResolvedM2Model& model);
    };
}
