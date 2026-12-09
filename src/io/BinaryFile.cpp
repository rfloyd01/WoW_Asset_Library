#include <wow/io/BinaryFile.h>

#include <fstream>
#include <limits>
#include <system_error>
#include <utility>

namespace wow::io
{
    using core::Error;
    using core::ErrorCode;
    using core::Result;

    BinaryFile::BinaryFile(
        std::filesystem::path path,
        std::vector<std::byte> data
    )
        : m_path(std::move(path)),
        m_data(std::move(data))
    {
    }

    Result<BinaryFile> BinaryFile::load(
        const std::filesystem::path& path
    )
    {
        // Open the file in binary mode and initially
        // position the cursor at the end.
        std::ifstream stream(
            path,
            std::ios::binary | std::ios::ate
        );

        if (!stream.is_open())
        {
            std::error_code ec;

            const bool exists =
                std::filesystem::exists(path, ec);

            if (!ec && !exists)
            {
                return Result<BinaryFile>::failure(
                    Error{
                        ErrorCode::FileNotFound,
                        "Binary file does not exist.",
                        std::nullopt
                    }
                );
            }

            return Result<BinaryFile>::failure(
                Error{
                    ErrorCode::FileOpenFailed,
                    "Unable to open binary file.",
                    std::nullopt
                }
            );
        }

        // Determine the size of the file.
        const auto endPosition = stream.tellg();

        if (endPosition == std::streampos(-1))
        {
            return Result<BinaryFile>::failure(
                Error{
                    ErrorCode::FileReadFailed,
                    "Unable to determine binary file size.",
                    std::nullopt
                }
            );
        }

        const auto fileSize =
            static_cast<std::streamoff>(endPosition);

        std::vector<std::byte> data;

        // Ensure the file size can be represented by
        // both our storage and the stream read operation.
        if (fileSize < 0 ||
            std::cmp_greater(fileSize, data.max_size()) ||
            std::cmp_greater(
                fileSize,
                (std::numeric_limits<std::streamsize>::max)()
            ))
        {
            return Result<BinaryFile>::failure(
                Error{
                    ErrorCode::FileReadFailed,
                    "Binary file is too large.",
                    std::nullopt
                }
            );
        }

        data.resize(static_cast<std::size_t>(fileSize));

        // Return to the beginning of the file.
        stream.seekg(0, std::ios::beg);

        if (!stream)
        {
            return Result<BinaryFile>::failure(
                Error{
                    ErrorCode::FileReadFailed,
                    "Unable to seek to beginning of file.",
                    std::nullopt
                }
            );
        }

        // Read the entire file into memory.
        if (!data.empty())
        {
            stream.read(
                reinterpret_cast<char*>(data.data()),
                static_cast<std::streamsize>(data.size())
            );

            if (!stream)
            {
                return Result<BinaryFile>::failure(
                    Error{
                        ErrorCode::FileReadFailed,
                        "Unable to read complete binary file.",
                        std::nullopt
                    }
                );
            }
        }

        return Result<BinaryFile>::success(
            BinaryFile(path, std::move(data))
        );
    }

    std::span<const std::byte>
        BinaryFile::data() const & noexcept
    {
        return m_data;
    }

    std::vector<std::byte> BinaryFile::releaseData() && noexcept
    {
        return std::exchange(m_data, {});
    }

    std::size_t BinaryFile::size() const noexcept
    {
        return m_data.size();
    }

    bool BinaryFile::empty() const noexcept
    {
        return m_data.empty();
    }

    const std::filesystem::path&
        BinaryFile::path() const & noexcept
    {
        return m_path;
    }
}