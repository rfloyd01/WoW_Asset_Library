#include "wow/loaders/TextureLoader.h"
#include "wow/formats/blp/BlpParser.h"
#include "wow/formats/blp/BlpDecoder.h"
namespace wow::loaders {
core::Result<assets::TextureAsset> TextureLoader::load(const resource_management::ResourceProvider& provider, const assets::ResourceIdentity& id) {
                using R = core::Result<assets::TextureAsset>;
                auto bytes = provider.read(id);
                if (!bytes) return R::failure(std::move(bytes).error());
                auto native = formats::blp::BlpParser::parseOwned(std::move(bytes).value().releaseData());
                if (!native) return R::failure(std::move(native).error());
                std::vector<assets::Image> images;
                images.reserve(native.value().mipmapCount());
                for (std::size_t i = 0; i < native.value().mipmapCount(); ++i) {
                    auto image = formats::blp::BlpDecoder::decodeMipmap(native.value(), i);
                    if (!image) return R::failure(std::move(image).error());
                    images.push_back(std::move(image).value());
                }
                return assets::TextureAsset::create(id, std::move(images));
}
}
