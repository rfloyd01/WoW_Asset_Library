#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <unordered_map>
#include <span>
#include <string>
#include "wow/assets/ResourceIdentity.h"

#include "wow/core/Result.h"

namespace wow::resource_management
{
    class AssetResourceIndex
    {
    public:
        // One index represents one logical dataset; physical roots are not identities.
        explicit AssetResourceIndex(std::string dataset = "wow.export")
            : m_dataset(std::move(dataset)) {}

        [[nodiscard]] const std::string& dataset() const noexcept { return m_dataset; }

        struct Registration
        {
            std::uint32_t fileDataId;
            std::filesystem::path path;
            std::string alias;
        };

        [[nodiscard]] core::Result<void> registerBatch(std::span<const Registration> entries);
        [[nodiscard]] core::Result<assets::ResourceIdentity> canonicalIdentity(
            const assets::ResourceIdentity& identity) const;

        [[nodiscard]]
        core::Result<void> registerFile(
            std::uint32_t fileDataId,
            const std::filesystem::path& path);

        [[nodiscard]]
        core::Result<std::filesystem::path> find(
            std::uint32_t fileDataId) const;

        [[nodiscard]]
        core::Result<std::filesystem::path> resolve(
            std::uint32_t fileDataId) const;

        [[nodiscard]]
        bool contains(
            std::uint32_t fileDataId) const noexcept;

        [[nodiscard]]
        std::size_t size() const noexcept;

        [[nodiscard]]
        bool empty() const noexcept;

        void clear() noexcept;

    private:
        std::string m_dataset;
        std::unordered_map<std::string, std::uint32_t> m_aliases;
        std::unordered_map<
            std::uint32_t,
            std::filesystem::path> m_files;

        std::unordered_map<
            std::filesystem::path,
            std::uint32_t> m_fileIds;
    };
}