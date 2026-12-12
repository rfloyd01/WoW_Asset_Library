#pragma once
#include "wow/formats/blp/BlpParser.h"
namespace wow::tools {
    inline const char* textureFormatName(
        wow::assets::TextureFormat format
    )
    {
        using wow::assets::TextureFormat;

        switch (format)
        {
        case TextureFormat::Indexed8:
            return "Indexed8";

        case TextureFormat::BC1:
            return "BC1 / DXT1";

        case TextureFormat::BC2:
            return "BC2 / DXT3";

        case TextureFormat::BC3:
            return "BC3 / DXT5";

        case TextureFormat::BGRA8:
            return "BGRA8";

        case TextureFormat::RGBA8:
            return "RGBA8";

        default:
            return "Unknown";
        }
    }

        inline const char* inventoryFallbackName(const formats::blp::BlpHeader& header)
        {
            if (header.type == formats::blp::BlpContentType::Jpeg)
            {
                return "JPEG";
            }

            if (header.type != formats::blp::BlpContentType::Direct)
            {
                return "Unknown type";
            }

            switch (static_cast<unsigned>(header.encoding))
            {
            case 1:
                return "Indexed8";

            case 2:
            {
                switch (header.alphaEncoding)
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

inline const char* inventoryFormatName(const formats::blp::BlpHeader& header) {
 auto result = formats::blp::BlpParser::classifyFormat(header);
 return result ? textureFormatName(result.value()) : inventoryFallbackName(header);
}
}
