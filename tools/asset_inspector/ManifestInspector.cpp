#include "ManifestInspector.h"

#include <cstddef>
#include <cstdint>
#include <iostream>
#include <span>
#include <string_view>
#include <unordered_map>

#include "wow/core/Error.h"
#include "wow/resource_management/AssetResourceIndex.h"
#include "wow/resource_management/WowExportManifestLoader.h"
#include "wow/resource_management/WowExportResourceReference.h"

namespace wow::tools
{
    namespace
    {
        struct InspectionStatistics
        {
            std::size_t references = 0;
            std::size_t available = 0;
            std::size_t missing = 0;
            std::size_t failed = 0;

            [[nodiscard]]
            bool passed() const noexcept
            {
                return missing == 0 &&
                    failed == 0;
            }
        };

        enum class ResourceStatus
        {
            Available,
            Missing,
            Failed
        };

        using ResourceStatuses =
            std::unordered_map<
            std::uint32_t,
            ResourceStatus>;

        void printError(
            const core::Error& error)
        {
            std::cerr
                << "Error: "
                << error.message
                << '\n';

            if (error.offset.has_value())
            {
                std::cerr
                    << "Offset: "
                    << error.offset.value()
                    << '\n';
            }
        }

        void inspectResource(
            const resource_management::WowExportResourceReference&
            resource,
            const resource_management::AssetResourceIndex& index,
            ResourceStatuses& statuses,
            InspectionStatistics& statistics)
        {
            ++statistics.references;

            std::cout
                << "\n  FileDataID: "
                << resource.fileDataId
                << "\n  Relative path: "
                << resource.relativePath
                << "\n  Physical path: "
                << resource.physicalPath.string()
                << '\n';

            const auto previous =
                statuses.find(resource.fileDataId);

            if (previous != statuses.end())
            {
                std::cout
                    << "  Status: ";

                switch (previous->second)
                {
                case ResourceStatus::Available:
                    std::cout << "FOUND";
                    break;

                case ResourceStatus::Missing:
                    std::cout << "MISSING";
                    break;

                case ResourceStatus::Failed:
                    std::cout << "ERROR";
                    break;
                }

                std::cout
                    << " (previously inspected)\n";

                return;
            }

            const auto result =
                index.resolve(resource.fileDataId);

            if (result)
            {
                statuses.emplace(
                    resource.fileDataId,
                    ResourceStatus::Available);

                ++statistics.available;

                std::cout
                    << "  Status: FOUND\n";

                return;
            }

            if (result.error().code ==
                core::ErrorCode::FileNotFound)
            {
                statuses.emplace(
                    resource.fileDataId,
                    ResourceStatus::Missing);

                ++statistics.missing;

                std::cout
                    << "  Status: MISSING\n";
            }
            else
            {
                statuses.emplace(
                    resource.fileDataId,
                    ResourceStatus::Failed);

                ++statistics.failed;

                std::cout
                    << "  Status: ERROR\n";
            }

            std::cout
                << "  Reason: "
                << result.error().message
                << '\n';
        }

        void inspectCollection(
            std::string_view name,
            std::span<
            const resource_management::WowExportResourceReference>
            collection,
            const resource_management::AssetResourceIndex& index,
            ResourceStatuses& statuses,
            InspectionStatistics& statistics)
        {
            std::cout
                << "\n"
                << name
                << " ("
                << collection.size()
                << ")\n"
                << "----------------------------------------\n";

            if (collection.empty())
            {
                std::cout << "  None\n";
                return;
            }

            for (const auto& resource : collection)
            {
                inspectResource(
                    resource,
                    index,
                    statuses,
                    statistics);
            }
        }

        void printSummary(
            const resource_management::AssetResourceIndex& index,
            const InspectionStatistics& statistics)
        {
            std::cout
                << "\nInspection Summary\n"
                << "----------------------------------------\n"
                << "Resource references: "
                << statistics.references
                << '\n'
                << "Unique resources:    "
                << index.size()
                << '\n'
                << "Duplicate references: "
                << statistics.references - index.size()
                << '\n'
                << "Available resources: "
                << statistics.available
                << '\n'
                << "Missing resources:   "
                << statistics.missing
                << '\n'
                << "Failed resources:    "
                << statistics.failed
                << '\n'
                << "\nValidation: "
                << (statistics.passed()
                    ? "PASSED"
                    : "FAILED")
                << '\n';
        }
    }

    int runManifestInspector(
        const std::filesystem::path& manifestPath,
        const std::filesystem::path& exportRoot)
    {
        std::cout
            << "WoW Export Manifest Inspector\n"
            << "========================================\n"
            << "Manifest: "
            << manifestPath.string()
            << '\n'
            << "Export root: "
            << exportRoot.string()
            << '\n';

        const auto manifestResult =
            resource_management::WowExportManifestLoader::load(
                manifestPath,
                exportRoot);

        if (!manifestResult)
        {
            printError(manifestResult.error());

            return 1;
        }

        const auto& manifest =
            manifestResult.value();

        std::cout
            << "\nManifest Information\n"
            << "----------------------------------------\n"
            << "Model FileDataID: "
            << manifest.fileDataId
            << '\n'
            << "Textures:        "
            << manifest.textureCount()
            << '\n'
            << "Regular skins:   "
            << manifest.skinCount()
            << '\n'
            << "LOD skins:       "
            << manifest.lodSkinCount()
            << '\n'
            << "Total references: "
            << manifest.resourceCount()
            << '\n';

        resource_management::AssetResourceIndex index;

        const auto registration =
            resource_management::WowExportManifestLoader::
            registerResources(
                manifest,
                index);

        if (!registration)
        {
            printError(registration.error());

            return 1;
        }

        std::cout
            << "\nResource registration: PASSED\n";

        InspectionStatistics statistics;

        ResourceStatuses statuses;

        statuses.reserve(index.size());

        inspectCollection(
            "Textures",
            manifest.textures,
            index,
            statuses,
            statistics);

        inspectCollection(
            "Regular skins",
            manifest.skins,
            index,
            statuses,
            statistics);

        inspectCollection(
            "LOD skins",
            manifest.lodSkins,
            index,
            statuses,
            statistics);

        printSummary(
            index,
            statistics);

        return statistics.passed() ? 0 : 1;
    }
}