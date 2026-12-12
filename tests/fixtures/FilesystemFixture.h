#pragma once
#include <chrono>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <span>
#include <string>
#include <stdexcept>
#include <system_error>
#include <utility>

namespace wow::tests::fixtures
{
    class TemporaryDirectory
    {
    public:
        TemporaryDirectory()
        {
            const auto stamp =
                std::chrono::steady_clock::now()
                .time_since_epoch()
                .count();

            const auto root =
                std::filesystem::temp_directory_path();

            for (std::size_t i = 0; i < 100; ++i)
            {
                auto candidate =
                    root /
                    ("wow_model_loader_" +
                        std::to_string(stamp) +
                        "_" +
                        std::to_string(i));

                if (std::filesystem::create_directory(
                    candidate))
                {
                    m_path = std::move(candidate);
                    return;
                }
            }
            throw std::runtime_error("Unable to allocate a unique temporary test directory");
        }

        ~TemporaryDirectory()
        {
            if (!m_path.empty())
            {
                std::error_code error;

                std::filesystem::remove_all(
                    m_path,
                    error);
            }
        }

        TemporaryDirectory(
            const TemporaryDirectory&) = delete;

        TemporaryDirectory& operator=(
            const TemporaryDirectory&) = delete;

        const std::filesystem::path&
            path() const noexcept
        {
            return m_path;
        }

    private:
        std::filesystem::path m_path;
    };

    inline bool writeFile(
        const std::filesystem::path& path,
        std::span<const std::byte> data)
    {
        std::ofstream output(
            path,
            std::ios::binary);

        if (!output)
        {
            return false;
        }

        output.write(
            reinterpret_cast<const char*>(
                data.data()),
            static_cast<std::streamsize>(
                data.size()));

        output.close();

        return static_cast<bool>(output);
    }
}
