#include "wow/loaders/TextureLoader.h"

#include <algorithm>
#include <utility>
#include <vector>

#include "wow/core/Error.h"
#include "wow/formats/blp/BlpParser.h"
#include "wow/formats/blp/BlpDecoder.h"

namespace wow::loaders
{
    core::Result<assets::TextureAsset> TextureLoader::load(
        const resource_management::ResourceProvider& provider,
        const assets::ResourceIdentity& id,
        TextureMipPolicy mipPolicy)
    {
        using Result = core::Result<assets::TextureAsset>;

        auto bytes = provider.read(id);

        if (!bytes)
        {
            return Result::failure(
                core::withContext(
                    std::move(bytes).error(),
                    "file loading"));
        }

        auto data =
            std::move(bytes).value().releaseData();

        const auto sourceBytes = data.size();

        auto native =
            formats::blp::BlpParser::parseOwned(
                std::move(data));

        if (!native)
        {
            return Result::failure(
                core::withContext(
                    std::move(native).error(),
                    "BLP parsing"));
        }

        const auto availableMipmaps =
            native.value().mipmapCount();

        const auto mipmapCount =
            mipPolicy == TextureMipPolicy::BaseMipOnly
            ? std::min<std::size_t>(
                availableMipmaps, 1)
            : availableMipmaps;

        std::vector<assets::Image> images;
        images.reserve(mipmapCount);

        for (std::size_t i = 0; i < mipmapCount; ++i)
        {
            auto image =
                formats::blp::BlpDecoder::decodeMipmap(
                    native.value(), i);

            if (!image)
            {
                return Result::failure(
                    core::withContext(
                        std::move(image).error(),
                        "BLP decoding"));
            }

            images.push_back(
                std::move(image).value());
        }

        return assets::TextureAsset::create(
            id,
            std::move(images),
            sourceBytes);
    }
}