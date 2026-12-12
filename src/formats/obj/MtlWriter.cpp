#include "wow/formats/obj/MtlWriter.h"

#include <cstddef>
#include <cstdint>
#include <fstream>
#include <limits>
#include <locale>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>
#include <unordered_set>

#include "wow/core/Error.h"
#include "wow/assets/BlendMode.h"
#include "wow/assets/TextureSamplerState.h"
#include "wow/assets/TextureCoordinateBinding.h"

namespace wow::formats::obj
{
    namespace
    {
        bool isSafeTokenCharacter(
            unsigned char character) noexcept
        {
            const bool isLetter =
                (character >= 'a' &&
                    character <= 'z') ||
                (character >= 'A' &&
                    character <= 'Z');

            const bool isDigit =
                character >= '0' &&
                character <= '9';

            return isLetter ||
                isDigit ||
                character == '_' ||
                character == '-' ||
                character == '.';
        }

        bool isSafeMaterialName(
            std::string_view name) noexcept
        {
            if (name.empty())
            {
                return false;
            }

            for (const unsigned char character : name)
            {
                if (!isSafeTokenCharacter(character))
                {
                    return false;
                }
            }

            return true;
        }

        bool isSafeRelativeTexturePath(
            std::string_view path) noexcept
        {
            if (path.empty())
            {
                return false;
            }

            std::size_t componentStart = 0;

            while (componentStart < path.size())
            {
                const auto separator =
                    path.find('/', componentStart);

                const auto componentEnd =
                    separator == std::string_view::npos
                    ? path.size()
                    : separator;

                const auto component =
                    path.substr(
                        componentStart,
                        componentEnd - componentStart);

                if (component.empty() ||
                    component == "." ||
                    component == ".." ||
                    component.front() == '-')
                {
                    return false;
                }

                for (const unsigned char character :
                component)
                {
                    if (!isSafeTokenCharacter(character))
                    {
                        return false;
                    }
                }

                if (separator == std::string_view::npos)
                {
                    return true;
                }

                componentStart = separator + 1;
            }

            return false;
        }

        bool isKnownAddressMode(
            assets::TextureAddressMode mode) noexcept
        {
            switch (mode)
            {
            case assets::TextureAddressMode::Clamp:
            case assets::TextureAddressMode::Repeat:
                return true;

            default:
                return false;
            }
        }

        core::Result<void> validateMapping(
            const ObjMaterialMapping& mapping)
        {
            std::unordered_set<std::string>
                materialNames;

            materialNames.reserve(
                mapping.materialCount());

            // Validate texture resource paths.

            for (std::size_t i = 0;
                i < mapping.textureCount();
                ++i)
            {
                const auto& texture =
                    mapping.textures[i];

                if (!isSafeRelativeTexturePath(
                    texture.relativePath))
                {
                    return core::Result<void>::failure({
                        core::ErrorCode::InvalidData,
                        "Invalid MTL texture path at index " +
                            std::to_string(i),
                        std::nullopt
                        });
                }
            }

            // Validate material definitions.

            for (std::size_t i = 0;
                i < mapping.materialCount();
                ++i)
            {
                const auto& material =
                    mapping.materials[i];

                if (!isSafeMaterialName(material.name))
                {
                    return core::Result<void>::failure({
                        core::ErrorCode::InvalidData,
                        "Invalid MTL material name at index " +
                            std::to_string(i),
                        std::nullopt
                        });
                }

                if (!materialNames.insert(
                    material.name).second)
                {
                    return core::Result<void>::failure({
                        core::ErrorCode::InvalidData,
                        "Duplicate MTL material name: " +
                            material.name,
                        std::nullopt
                        });
                }

                if (material.diffuseTextureIndex >=
                    mapping.textureCount())
                {
                    return core::Result<void>::failure({
                        core::ErrorCode::OutOfBounds,
                        "Invalid texture reference in MTL material " +
                            material.name,
                        std::nullopt
                        });
                }

                switch (material.state.blendMode)
                {
                case assets::BlendMode::Opaque:
                case assets::BlendMode::Masked:
                    break;

                default:
                    return core::Result<void>::failure({
                        core::ErrorCode::UnsupportedFormat,
                        "Unsupported blend mode in MTL material " +
                            material.name,
                        std::nullopt
                        });
                }

                if (material.coordinates.source !=
                    assets::TextureCoordinateSource::UV0)
                {
                    return core::Result<void>::failure({
                        core::ErrorCode::UnsupportedFormat,
                        "Unsupported texture coordinates in MTL material " +
                            material.name,
                        std::nullopt
                        });
                }

                if (!isKnownAddressMode(
                    material.sampler.addressU) ||
                    !isKnownAddressMode(
                        material.sampler.addressV))
                {
                    return core::Result<void>::failure({
                        core::ErrorCode::InvalidData,
                        "Invalid texture addressing mode in MTL material " +
                            material.name,
                        std::nullopt
                        });
                }

                if (material.sampler.addressU !=
                    material.sampler.addressV)
                {
                    return core::Result<void>::failure({
                        core::ErrorCode::UnsupportedFormat,
                        "Mixed texture addressing modes in MTL material " +
                            material.name,
                        std::nullopt
                        });
                }

                if (material.useTextureAlpha !=
                    material.isMasked())
                {
                    return core::Result<void>::failure({
                        core::ErrorCode::InvalidData,
                        "Inconsistent alpha usage in MTL material " +
                            material.name,
                        std::nullopt
                        });
                }
            }

            return core::Result<void>::success();
        }

        void writeMaterial(
            std::ostream& buffer,
            const ObjMaterial& material,
            const ObjTextureResource& texture)
        {
            const auto clamp =
                material.sampler.addressU ==
                assets::TextureAddressMode::Clamp
                ? "on"
                : "off";

            const auto illuminationModel =
                material.state.unlit ? 0 : 1;

            buffer
                << "newmtl "
                << material.name << '\n'
                << "Ka 0 0 0\n"
                << "Kd 1 1 1\n"
                << "Ks 0 0 0\n"
                << "d 1\n"
                << "illum "
                << illuminationModel << '\n';

            buffer
                << "map_Kd -clamp "
                << clamp << ' '
                << texture.relativePath << '\n';

            if (material.useTextureAlpha)
            {
                buffer
                    << "map_d -imfchan m -clamp "
                    << clamp << ' '
                    << texture.relativePath << '\n';
            }

            buffer << '\n';
        }

        core::Result<void> writeValidated(
            std::ostream& output,
            const ObjMaterialMapping& mapping)
        {
            std::ostringstream buffer;

            buffer.imbue(std::locale::classic());

            buffer
                << "# Generated by WoWAssetLibrary\n"
                << "# Materials: "
                << mapping.materialCount() << '\n'
                << "# Texture resources: "
                << mapping.textureCount() << "\n\n";

            for (const auto& material :
                mapping.materials)
            {
                const auto& texture =
                    mapping.textures[
                        material.diffuseTextureIndex];

                writeMaterial(
                    buffer,
                    material,
                    texture);
            }

            if (!buffer)
            {
                return core::Result<void>::failure({
                    core::ErrorCode::FileWriteFailed,
                    "Failed to serialize MTL data.",
                    std::nullopt
                    });
            }

            const auto text = buffer.str();

            if (text.size() >
                static_cast<std::uintmax_t>(
                    std::numeric_limits<
                    std::streamsize>::max()))
            {
                return core::Result<void>::failure({
                    core::ErrorCode::FileWriteFailed,
                    "MTL data exceeds stream capacity.",
                    std::nullopt
                    });
            }

            output.write(
                text.data(),
                static_cast<std::streamsize>(
                    text.size()));

            if (!output)
            {
                return core::Result<void>::failure({
                    core::ErrorCode::FileWriteFailed,
                    "Failed to write MTL data.",
                    std::nullopt
                    });
            }

            return core::Result<void>::success();
        }
    }

    core::Result<void> MtlWriter::write(
        std::ostream& output,
        const ObjMaterialMapping& mapping)
    {
        const auto validation =
            validateMapping(mapping);

        if (!validation)
        {
            return validation;
        }

        return writeValidated(
            output,
            mapping);
    }

    core::Result<void> MtlWriter::write(
        const std::filesystem::path& path,
        const ObjMaterialMapping& mapping)
    {
        const auto validation =
            validateMapping(mapping);

        if (!validation)
        {
            return validation;
        }

        std::ofstream output{
            path,
            std::ios::out | std::ios::trunc
        };

        if (!output)
        {
            return core::Result<void>::failure({
                core::ErrorCode::FileOpenFailed,
                "Failed to open MTL file: " +
                    path.string(),
                std::nullopt
                });
        }

        const auto result =
            writeValidated(
                output,
                mapping);

        if (!result)
        {
            return result;
        }

        output.close();

        if (!output)
        {
            return core::Result<void>::failure({
                core::ErrorCode::FileWriteFailed,
                "Failed to finalize MTL file: " +
                    path.string(),
                std::nullopt
                });
        }

        return core::Result<void>::success();
    }
}