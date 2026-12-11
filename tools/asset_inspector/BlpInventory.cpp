#include "BlpInventory.h"
#include <wow/formats/blp/BlpParser.h>

#include <wow/io/BinaryReader.h>
#include <wow/io/FourCC.h>

#include <algorithm>
#include <array>
#include <cctype>
#include <compare>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <span>
#include <string>
#include <system_error>
#include <vector>

namespace wow::tools
{
    namespace
    {
        inline constexpr io::FourCC Blp2Magic{ "BLP2" };
        constexpr std::size_t HeaderSize = 148;
        constexpr std::size_t MaxSamples = 3;

        struct FormatKey
        {
            std::uint32_t type = 0;
            std::uint8_t encoding = 0;
            std::uint8_t alphaDepth = 0;
            std::uint8_t alphaEncoding = 0;

            auto operator<=>(
                const FormatKey&
                ) const = default;
        };

        struct FormatStats
        {
            std::size_t count = 0;

            std::uint64_t totalBytes = 0;

            std::vector<std::filesystem::path>
                samples;
        };

        bool isBlpFile(
            const std::filesystem::path& path
        )
        {
            auto extension = path.extension().string();

            std::transform(
                extension.begin(),
                extension.end(),
                extension.begin(),
                [](unsigned char c)
                {
                    return static_cast<char>(
                        std::tolower(c)
                        );
                }
            );

            return extension == ".blp";
        }

        const char* formatName(const FormatKey& key)
        {
            if (key.type == 0)
            {
                return "JPEG";
            }

            if (key.type != 1)
            {
                return "Unknown type";
            }

            switch (key.encoding)
            {
            case 1:
                return "Indexed8";

            case 2:
            {
                switch (key.alphaEncoding)
                {
                case 0:
                    return "BC1 / DXT1";

                case 1:
                    return "BC2 / DXT3";

                case 7:
                    return "BC3 / DXT5";

                default:
                    return "Unknown DXT";
                }
            }

            case 3:
                return "BGRA8";

            default:
                return "Unknown encoding";
            }
        }

        bool isSupported(const FormatKey& key)
        {
            formats::blp::BlpHeader header{};
            header.type = static_cast<formats::blp::BlpContentType>(key.type);
            header.encoding = static_cast<formats::blp::BlpEncoding>(key.encoding);
            header.alphaDepth = key.alphaDepth;
            header.alphaEncoding = key.alphaEncoding;
            return static_cast<bool>(formats::blp::BlpParser::classifyFormat(header));
        }
    }

    int runBlpInventory(
        const std::filesystem::path& root
    )
    {
        std::error_code ec;

        if (!std::filesystem::is_directory(root, ec))
        {
            std::cerr
                << "Invalid inventory directory: "
                << root.string()
                << '\n';

            return 1;
        }

        std::cout
            << "WoW BLP Inventory\n"
            << "-----------------\n\n"
            << "Root: " << root.string()
            << "\n\n";

        std::map<FormatKey, FormatStats> inventory;
        std::map<io::FourCC, std::size_t> otherVersions;

        std::size_t discovered = 0;
        std::size_t inspected = 0;
        std::size_t supported = 0;
        std::size_t unsupported = 0;
        std::size_t failed = 0;
        std::size_t traversalErrors = 0;

        std::filesystem::recursive_directory_iterator it(
            root,
            std::filesystem::directory_options::
            skip_permission_denied,
            ec
        );

        const std::filesystem::
            recursive_directory_iterator end;

        if (ec)
        {
            std::cerr
                << "Unable to scan directory: "
                << ec.message()
                << '\n';

            return 1;
        }

        while (it != end)
        {
            const auto entry = *it;

            it.increment(ec);

            if (ec)
            {
                ++traversalErrors;

                std::cerr
                    << "Directory traversal error: "
                    << ec.message()
                    << '\n';

                ec.clear();
            }

            if (!isBlpFile(entry.path()))
            {
                continue;
            }

            std::error_code fileEc;

            if (!entry.is_regular_file(fileEc))
            {
                continue;
            }

            ++discovered;

            std::ifstream stream(
                entry.path(),
                std::ios::binary
            );

            if (!stream)
            {
                ++failed;
                continue;
            }

            std::array<std::byte, HeaderSize> buffer{};

            stream.read(
                reinterpret_cast<char*>(buffer.data()),
                static_cast<std::streamsize>(
                    buffer.size()
                    )
            );

            const auto bytesRead = stream.gcount();

            if (bytesRead < 4)
            {
                ++failed;
                continue;
            }

            io::BinaryReader reader(
                std::span<const std::byte>{
                buffer.data(),
                    static_cast<std::size_t>(bytesRead)
            }
            );

            const io::FourCC magic{ reader.readAt<std::uint32_t>(0).value() };

            if (magic != Blp2Magic)
            {
                ++otherVersions[magic];
                ++unsupported;
                continue;
            }

            if (bytesRead <
                static_cast<std::streamsize>(HeaderSize))
            {
                ++failed;
                continue;
            }

            const FormatKey key{
                reader.readAt<std::uint32_t>(4).value(),
                reader.readAt<std::uint8_t>(8).value(),
                reader.readAt<std::uint8_t>(9).value(),
                reader.readAt<std::uint8_t>(10).value()
            };

            auto& stats = inventory[key];

            ++stats.count;
            ++inspected;

            const auto fileSize =
                entry.file_size(fileEc);

            if (!fileEc)
            {
                stats.totalBytes += fileSize;
            }

            if (stats.samples.size() < MaxSamples)
            {
                stats.samples.push_back(entry.path());
            }

            if (isSupported(key))
            {
                ++supported;
            }
            else
            {
                ++unsupported;
            }

            if (discovered % 1000 == 0)
            {
                std::cout
                    << "Discovered "
                    << discovered
                    << " BLP files...\n";
            }
        }

        std::cout
            << "\n========================================\n"
            << "Inventory summary\n"
            << "========================================\n\n";

        std::cout
            << "Discovered:       " << discovered << '\n'
            << "BLP2 inspected:   " << inspected << '\n'
            << "Supported:        " << supported << '\n'
            << "Unsupported:      " << unsupported << '\n'
            << "Failed reads:     " << failed << '\n'
            << "Traversal errors: " << traversalErrors << '\n'
            << "Unique formats:   " << inventory.size()
            << "\n\n";

        std::cout
            << std::left
            << std::setw(20) << "Format"
            << std::setw(8) << "Type"
            << std::setw(10) << "Encoding"
            << std::setw(12) << "Alpha depth"
            << std::setw(12) << "Alpha enc."
            << std::setw(12) << "Count"
            << "Supported\n";

        std::cout << std::string(85, '-') << '\n';

        for (const auto& [key, stats] : inventory)
        {
            std::cout
                << std::left
                << std::setw(20)
                << formatName(key)

                << std::setw(8)
                << key.type

                << std::setw(10)
                << static_cast<unsigned>(key.encoding)

                << std::setw(12)
                << static_cast<unsigned>(key.alphaDepth)

                << std::setw(12)
                << static_cast<unsigned>(key.alphaEncoding)

                << std::setw(12)
                << stats.count

                << (isSupported(key) ? "Yes" : "No")
                << '\n';
        }

        if (!otherVersions.empty())
        {
            std::cout
                << "\nOther file signatures:\n";

            for (const auto& [magic, count] : otherVersions)
            {
                std::cout
                    << "  Magic: 0x"
                    << std::hex
                    << std::uppercase
                    << magic.toString()
                    << std::dec
                    << " | Count: "
                    << count
                    << '\n';
            }
        }

        std::cout
            << "\n========================================\n"
            << "Representative files\n"
            << "========================================\n";

        for (const auto& [key, stats] : inventory)
        {
            std::cout
                << '\n'
                << formatName(key)
                << " | Type: " << key.type
                << " | Encoding: "
                << static_cast<unsigned>(key.encoding)
                << " | Alpha depth: "
                << static_cast<unsigned>(key.alphaDepth)
                << " | Alpha encoding: "
                << static_cast<unsigned>(key.alphaEncoding)
                << '\n';

            std::cout
                << "  Total files: "
                << stats.count
                << '\n';

            std::cout
                << "  Total file bytes: "
                << stats.totalBytes
                << '\n';

            for (const auto& sample : stats.samples)
            {
                std::cout
                    << "  - "
                    << sample.string()
                    << '\n';
            }
        }

        std::cout << '\n';

        return failed == 0 && traversalErrors == 0
            ? 0
            : 1;
    }
}