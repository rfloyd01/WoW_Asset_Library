#pragma once

#include <wow/core/Result.h>

#include <cstddef>
#include <filesystem>
#include <span>
#include <vector>

namespace wow::io
{
	class BinaryFile
	{
	public:
        BinaryFile(const BinaryFile&) = delete;
        BinaryFile& operator=(const BinaryFile&) = delete;
        BinaryFile(BinaryFile&&) noexcept = default;
        BinaryFile& operator=(BinaryFile&&) noexcept = default;

        // Transfers the buffer; retains the path and leaves the buffer empty.
        [[nodiscard]]
        std::vector<std::byte> releaseData() && noexcept;


		[[nodiscard]]
		static core::Result<BinaryFile> load(const std::filesystem::path& path);

		[[nodiscard]]
		std::span<const std::byte> data() const & noexcept;
        std::span<const std::byte> data() const && = delete;

		[[nodiscard]]
		std::size_t size() const noexcept;

		[[nodiscard]]
		bool empty() const noexcept;

		[[nodiscard]]
		const std::filesystem::path& path() const & noexcept;
        const std::filesystem::path& path() const && = delete;

	private:

		BinaryFile(std::filesystem::path path, std::vector<std::byte> data);

		std::filesystem::path m_path;
		std::vector<std::byte> m_data;
	};
}