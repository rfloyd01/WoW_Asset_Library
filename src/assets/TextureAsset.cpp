#include "wow/assets/TextureAsset.h"

#include <algorithm>

namespace wow::assets
{
    core::Result<TextureAsset> TextureAsset::create(
        ResourceIdentity identity,
        std::vector<Image> mipmaps,
        std::optional<std::size_t> sourceBytes)
    {
        using Result = core::Result<TextureAsset>;

        const auto invalid = [](const char* message)
            {
                return Result::failure(
                    core::Error{
                        core::ErrorCode::InvalidArgument,
                        message,
                        std::nullopt
                    });
            };

        if (!identity.valid())
            return invalid("Texture asset identity is invalid.");

        if (mipmaps.empty())
            return invalid("Texture asset requires a base mipmap.");

        auto width = mipmaps.front().width();
        auto height = mipmaps.front().height();

        for (std::size_t i = 0; i < mipmaps.size(); ++i)
        {
            const auto& image = mipmaps[i];

            if (width == 0 ||
                height == 0 ||
                image.width() != width ||
                image.height() != height ||
                image.pixelCount() !=
                static_cast<std::uint64_t>(width) * height)
            {
                return invalid(
                    "Texture asset mipmap dimensions or storage are invalid.");
            }

            if (width == 1 &&
                height == 1 &&
                i + 1 < mipmaps.size())
            {
                return invalid(
                    "Texture asset mipmap chain exceeds 1x1.");
            }

            width = std::max(1u, width / 2);
            height = std::max(1u, height / 2);
        }

        return Result::success(
            TextureAsset(
                std::move(identity),
                std::move(mipmaps),
                sourceBytes));
    }
}