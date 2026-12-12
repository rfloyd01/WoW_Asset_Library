#pragma once
#include "wow/assets/ResourceIdentity.h"
#include "wow/core/Result.h"
#include "wow/resource_management/BinaryResource.h"

namespace wow::resource_management
{
    class ResourceProvider
    {
    public:
        virtual ~ResourceProvider() = default;
        // Acquisition returns independent owning storage; no parser or filesystem contract.
        [[nodiscard]] virtual core::Result<BinaryResource> read(
            const assets::ResourceIdentity& identity) const = 0;
    };
}
