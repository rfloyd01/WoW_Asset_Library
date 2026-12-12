#pragma once
#include <cstddef>
#include <span>
#include <vector>
#include <utility>

namespace wow::resource_management
{
    // Move-only owning bytes. Views remain valid only while the owner retains storage.
    class BinaryResource
    {
    public:
        explicit BinaryResource(std::vector<std::byte> bytes) noexcept
            : m_bytes(std::move(bytes)) {}
        BinaryResource(const BinaryResource&) = delete;
        BinaryResource& operator=(const BinaryResource&) = delete;
        BinaryResource(BinaryResource&&) noexcept = default;
        BinaryResource& operator=(BinaryResource&&) noexcept = default;
        [[nodiscard]] std::span<const std::byte> data() const & noexcept { return m_bytes; }
        std::span<const std::byte> data() const && = delete;
        [[nodiscard]] std::size_t size() const noexcept { return m_bytes.size(); }
        [[nodiscard]] std::vector<std::byte> releaseData() && noexcept
        { return std::exchange(m_bytes, {}); }
    private:
        std::vector<std::byte> m_bytes;
    };
}
