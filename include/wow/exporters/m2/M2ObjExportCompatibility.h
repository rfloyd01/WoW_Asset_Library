#pragma once
#include "wow/core/Result.h"
#include "wow/assembly/ResolvedM2Model.h"

namespace wow::exporters::m2
{
    // Transitional diagnostic consistency check for callers retaining native records.
    // Not required for common-only export. Remove/revisit with W9.1 diagnostic cleanup.
    class M2ObjExportCompatibility
    {
    public:
        [[nodiscard]] static core::Result<void> validate(const assembly::ResolvedM2Model& model);
    };
}
