#include "BlpInspector.h"
#include "BlpFormatPresentation.h"
#include <wow/io/BinaryFile.h>
#include <wow/formats/blp/BlpParser.h>
#include <wow/formats/blp/BlpDecoder.h>
#include <wow/formats/tga/TgaWriter.h>


#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <system_error>
#include <string>
#include <string_view>
#include <vector>

namespace
{
    using namespace wow::formats::blp;
    using wow::io::BinaryFile;

    bool exportBlpMipmaps(
        const wow::formats::blp::BlpTexture& texture,
        const std::filesystem::path& sourcePath
    )
    {
        using wow::formats::blp::BlpDecoder;
        using wow::formats::tga::TgaWriter;

        namespace fs = std::filesystem;

        const auto outputDirectory =
            fs::path{ WOW_RESOURCE_DIR } /
            "generated" /
            "textures" /
            sourcePath.stem();

        std::error_code ec;

        fs::create_directories(outputDirectory, ec);

        if (ec)
        {
            std::cerr
                << "Failed to create output directory: "
                << ec.message()
                << '\n';

            return false;
        }

        std::cout << "\nExporting mipmaps:\n";

        for (const auto& mipmap : texture.mipmaps())
        {
            auto imageResult = BlpDecoder::decodeMipmap(
                texture,
                mipmap.level
            );

            if (!imageResult)
            {
                std::cerr
                    << "Decode failed for mipmap "
                    << mipmap.level
                    << ": "
                    << imageResult.error().message
                    << '\n';

                return false;
            }

            const auto& image = imageResult.value();

            const auto outputPath =
                outputDirectory /
                (
                    "mip_" +
                    std::to_string(mipmap.level) +
                    ".tga"
                    );

            auto writeResult = TgaWriter::write(
                image,
                outputPath
            );

            if (!writeResult)
            {
                std::cerr
                    << "Export failed: "
                    << writeResult.error().message
                    << '\n';

                return false;
            }

            std::cout
                << "  Mip " << mipmap.level
                << ": "
                << image.width()
                << " x "
                << image.height()
                << " -> "
                << outputPath.filename().string()
                << '\n';
        }

        std::cout
            << "Export directory: "
            << outputDirectory.string()
            << '\n';

        return true;
    }

    bool inspectBlp(const std::filesystem::path& path)
    {
        auto fileResult = BinaryFile::load(path);

        if (!fileResult)
        {
            std::cerr << "File loading failed: "
                << fileResult.error().message
                << '\n';

            return false;
        }

        const auto& file = fileResult.value();

        auto textureResult =
            BlpParser::parse(file.data());

        if (!textureResult)
        {
            const auto& error = textureResult.error();

            std::cerr << "BLP parsing failed: "
                << error.message << '\n';

            if (error.offset)
            {
                std::cerr << "Error offset: "
                    << *error.offset << '\n';
            }

            return false;
        }

        const auto& texture = textureResult.value();
        const auto& header = texture.header();

        std::cout << "Size: "
            << file.size() << " bytes\n";

        std::cout << "Magic: BLP2\n";

        std::cout << "Type: "
            << static_cast<std::uint32_t>(header.type)
            << '\n';

        std::cout << "Encoding: "
            << static_cast<unsigned int>(header.encoding)
            << '\n';

        std::cout << "Alpha depth: "
            << +header.alphaDepth << '\n';

        std::cout << "Alpha encoding: "
            << +header.alphaEncoding << '\n';

        std::cout << "Has mipmaps: "
            << +header.hasMipmaps << '\n';

        std::cout << "Width: "
            << header.width << '\n';

        std::cout << "Height: "
            << header.height << '\n';

        std::cout << "Mipmap count: "
            << header.mipmapCount() << '\n';

        std::cout << "\nMipmap table:\n\n";

        std::cout << std::left
            << std::setw(8) << "Level"
            << std::setw(10) << "Width"
            << std::setw(10) << "Height"
            << std::setw(12) << "Offset"
            << std::setw(12) << "Size"
            << '\n';

        std::uint64_t totalPayloadSize = 0;

        for (std::size_t i = 0; i < BlpMaxMipmaps; ++i)
        {
            const auto offset = header.mipmapOffsets[i];
            const auto size = header.mipmapSizes[i];

            if (offset == 0 && size == 0)
            {
                continue;
            }

            const auto width =
                std::max(1u, header.width >> i);

            const auto height =
                std::max(1u, header.height >> i);

            std::cout << std::left
                << std::setw(8) << i
                << std::setw(10) << width
                << std::setw(10) << height
                << std::setw(12) << offset
                << std::setw(12) << size
                << '\n';

            totalPayloadSize += size;
        }

        const auto accountedSize =
            Blp2DataOffset + totalPayloadSize;

        std::cout << "\nHeader and palette: "
            << Blp2DataOffset << " bytes\n";

        std::cout << "Total mipmap payload: "
            << totalPayloadSize << " bytes\n";

        std::cout << "Total accounted size: "
            << accountedSize << " bytes\n";

        std::cout << "File size matches: "
            << std::boolalpha
            << (accountedSize == file.size())
            << '\n';

        std::cout << "\nParsed texture:\n";

        std::cout << "Format: "
            << wow::tools::textureFormatName(texture.format())
            << '\n';

        std::cout << "Owned payload size: "
            << texture.dataSize()
            << " bytes\n";

        std::cout << "Validated mipmaps: "
            << texture.mipmapCount()
            << '\n';

        bool payloadsMatch = true;

        for (const auto& mipmap : texture.mipmaps())
        {
            auto mipmapResult =
                texture.mipmapData(mipmap.level);

            if (!mipmapResult)
            {
                payloadsMatch = false;
                break;
            }

            const auto extracted = mipmapResult.value();

            const auto original = file.data().subspan(
                header.mipmapOffsets[mipmap.level],
                header.mipmapSizes[mipmap.level]
            );

            if (!std::equal(
                extracted.begin(),
                extracted.end(),
                original.begin(),
                original.end()
            ))
            {
                payloadsMatch = false;
                break;
            }
        }

        std::cout << "Payloads match original: "
            << std::boolalpha
            << payloadsMatch
            << '\n';

        if (!payloadsMatch)
        {
            return false;
        }

        return exportBlpMipmaps(
            texture,
            file.path()
        );
    }
}

int wow::tools::runBlpInspector()
{
    std::cout << "WoW Asset Inspector\n";
    std::cout << "-------------------\n\n";

    const auto directory =
        std::filesystem::path{ WOW_RESOURCE_DIR }
    / "test_assets";

    std::vector<std::filesystem::path> files;

    std::error_code ec;

    std::filesystem::directory_iterator iterator(
        directory, ec
    );

    const std::filesystem::directory_iterator end;

    while (!ec && iterator != end)
    {
        const auto& entry = *iterator;

        if (entry.is_regular_file(ec) &&
            entry.path().extension() == ".blp")
        {
            files.push_back(entry.path());
        }

        if (!ec)
        {
            iterator.increment(ec);
        }
    }

    if (ec)
    {
        std::cerr << "Directory scan failed: "
            << ec.message() << '\n';

        return 1;
    }

    std::sort(files.begin(), files.end());

    std::cout << "Discovered "
        << files.size()
        << " BLP files.\n";

    std::size_t succeeded = 0;
    std::size_t failed = 0;

    for (const auto& path : files)
    {
        std::cout << "\n"
            << "========================================\n";

        std::cout << "File: "
            << path.filename().string()
            << '\n';

        std::cout
            << "========================================\n\n";

        if (inspectBlp(path))
        {
            ++succeeded;
        }
        else
        {
            ++failed;
        }
    }

    std::cout << "\n"
        << "========================================\n";

    std::cout << "Inspection summary\n";
    std::cout << "========================================\n";

    std::cout << "Discovered: " << files.size() << '\n';
    std::cout << "Succeeded:  " << succeeded << '\n';
    std::cout << "Failed:     " << failed << '\n';

    return failed == 0 && !files.empty() ? 0 : 1;
}