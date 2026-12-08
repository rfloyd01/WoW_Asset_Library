#include "wow/formats/m2/M2HeaderParser.h"

#include <array>
#include <string>
#include <utility>

#include "wow/core/Error.h"
#include "wow/io/BinaryReader.h"
#include "wow/formats/m2/M2Material.h"
#include "wow/formats/m2/M2Texture.h"
#include "wow/formats/m2/M2LookupParser.h"

namespace wow::formats::m2
{
    namespace
    {
        math::Vector3 readVector3(
            io::BinaryReader& reader)
        {
            return {
                reader.read<float>().value(),
                reader.read<float>().value(),
                reader.read<float>().value()
            };
        }

        math::BoundingBox readBoundingBox(
            io::BinaryReader& reader)
        {
            return {
                readVector3(reader),
                readVector3(reader)
            };
        }

        M2Array readArray(
            io::BinaryReader& reader)
        {
            return M2Array::read(reader).value();
        }

        core::Result<void> validateArray(
            const M2Array& array,
            std::span<const std::byte> modelData,
            std::size_t elementSize,
            std::size_t headerSize,
            const char* name)
        {
            if (!array.empty() &&
                array.offset < headerSize)
            {
                return core::Result<void>::failure({
                    core::ErrorCode::InvalidData,
                    std::string{"M2 array overlaps header: "} +
                        name + ".",
                    array.offset
                    });
            }

            const auto result =
                array.resolve(modelData, elementSize);

            if (!result)
            {
                auto error = result.error();

                error.message =
                    std::string{ "Invalid M2 array " } +
                    name + ": " +
                    error.message;

                return core::Result<void>::failure(
                    std::move(error));
            }

            return core::Result<void>::success();
        }

        core::Result<std::string> readModelName(
            const M2Array& descriptor,
            std::span<const std::byte> modelData)
        {
            const auto result =
                descriptor.resolve(modelData, 1);

            if (!result)
            {
                return core::Result<std::string>::failure(
                    result.error());
            }

            const auto bytes = result.value();

            if (bytes.empty())
            {
                return core::Result<std::string>::success(
                    std::string{});
            }

            if (bytes.back() != std::byte{ 0 })
            {
                return core::Result<std::string>::failure({
                    core::ErrorCode::InvalidData,
                    "M2 model name is not null-terminated.",
                    static_cast<std::size_t>(
                        descriptor.offset) +
                        bytes.size() - 1
                    });
            }

            std::string name;

            name.reserve(bytes.size() - 1);

            for (std::size_t i = 0;
                i < bytes.size() - 1;
                ++i)
            {
                name.push_back(
                    std::to_integer<char>(bytes[i]));
            }

            return core::Result<std::string>::success(
                std::move(name));
        }

        core::Result<void> validateHeaderArrays(
            const M2Header& header,
            std::span<const std::byte> modelData)
        {
            struct ArrayInfo
            {
                const M2Array& array;
                std::size_t elementSize;
                const char* name;
            };

            const std::array arrays{
                ArrayInfo{header.nameDescriptor, 1, "name"},
                ArrayInfo{header.globalSequences, 4, "globalSequences"},
                ArrayInfo{header.animations, 64, "animations"},
                ArrayInfo{header.animationLookup, M2LookupRecordSize, "animationLookup"},
                ArrayInfo{header.bones, 88, "bones"},
                ArrayInfo{header.keyBoneLookup, M2LookupRecordSize, "keyBoneLookup"},
                ArrayInfo{header.vertices, 48, "vertices"},
                ArrayInfo{header.colors, 40, "colors"},
                ArrayInfo{header.textures, M2TextureRecordSize, "textures"},
                ArrayInfo{header.textureWeights, 20, "textureWeights"},
                ArrayInfo{header.textureTransforms, 60, "textureTransforms"},
                ArrayInfo{header.replaceableTextureLookup, M2LookupRecordSize, "replaceableTextureLookup"},
                ArrayInfo{header.materials, M2MaterialRecordSize, "materials"},
                ArrayInfo{header.boneLookup, M2LookupRecordSize, "boneLookup"},
                ArrayInfo{header.textureLookup, M2LookupRecordSize, "textureLookup"},
                ArrayInfo{header.textureCoordinateLookup, M2LookupRecordSize, "textureCoordinateLookup"},
                ArrayInfo{header.textureWeightLookup, M2LookupRecordSize, "textureWeightLookup"},
                ArrayInfo{header.textureTransformLookup, M2LookupRecordSize, "textureTransformLookup"},
                ArrayInfo{header.collisionIndices, 2, "collisionIndices"},
                ArrayInfo{header.collisionVertices, 12, "collisionVertices"},
                ArrayInfo{header.collisionNormals, 12, "collisionNormals"},
                ArrayInfo{header.attachments, 40, "attachments"},
                ArrayInfo{header.attachmentLookup, M2LookupRecordSize, "attachmentLookup"},
                ArrayInfo{header.cameraLookup, M2LookupRecordSize, "cameraLookup"},

                // Minimum range validation only.
                // Exact record sizes will be introduced
                // with their respective parsers.
                ArrayInfo{header.events, 1, "events"},
                ArrayInfo{header.lights, 1, "lights"},
                ArrayInfo{header.cameras, 1, "cameras"},
                ArrayInfo{header.ribbonEmitters, 1, "ribbonEmitters"},
                ArrayInfo{header.particleEmitters, 1, "particleEmitters"}
            };

            for (const auto& info : arrays)
            {
                const auto result = validateArray(
                    info.array,
                    modelData,
                    info.elementSize,
                    header.headerSize(),
                    info.name);

                if (!result)
                {
                    return result;
                }
            }

            if (header.textureCombinerCombos)
            {
                const auto result = validateArray(
                    header.textureCombinerCombos.value(),
                    modelData,
                    2,
                    header.headerSize(),
                    "textureCombinerCombos");

                if (!result)
                {
                    return result;
                }
            }

            return core::Result<void>::success();
        }

        
    }

    core::Result<M2Header> M2HeaderParser::parse(
        std::span<const std::byte> modelData)
    {
        io::BinaryReader reader{ modelData };

        if (modelData.size() < 8)
        {
            return core::Result<M2Header>::failure({
                core::ErrorCode::OutOfBounds,
                "Incomplete MD20 model prefix.",
                modelData.size()
                });
        }

        M2Header header;

        header.magic = io::FourCC{
            reader.read<std::uint32_t>().value()
        };

        if (header.magic != M2HeaderMagic)
        {
            return core::Result<M2Header>::failure({
                core::ErrorCode::InvalidMagic,
                "Invalid MD20 header signature.",
                0
                });
        }

        header.version =
            reader.read<std::uint32_t>().value();

        if (header.version != M2SupportedVersion)
        {
            return core::Result<M2Header>::failure({
                core::ErrorCode::UnsupportedVersion,
                "Unsupported MD20 model version: " +
                    std::to_string(header.version) + ".",
                4
                });
        }

        if (modelData.size() < M2BaseHeaderSize)
        {
            return core::Result<M2Header>::failure({
                core::ErrorCode::OutOfBounds,
                "Incomplete MD20 base header.",
                modelData.size()
                });
        }

        header.nameDescriptor = readArray(reader);

        header.globalFlags =
            reader.read<std::uint32_t>().value();

        if (modelData.size() < header.headerSize())
        {
            return core::Result<M2Header>::failure({
                core::ErrorCode::OutOfBounds,
                "Incomplete MD20 extended header.",
                modelData.size()
                });
        }

        header.globalSequences = readArray(reader);
        header.animations = readArray(reader);
        header.animationLookup = readArray(reader);

        header.bones = readArray(reader);
        header.keyBoneLookup = readArray(reader);

        header.vertices = readArray(reader);

        header.skinProfileCount =
            reader.read<std::uint32_t>().value();

        header.colors = readArray(reader);
        header.textures = readArray(reader);
        header.textureWeights = readArray(reader);
        header.textureTransforms = readArray(reader);

        header.replaceableTextureLookup = readArray(reader);

        header.materials = readArray(reader);

        header.boneLookup = readArray(reader);
        header.textureLookup = readArray(reader);
        header.textureCoordinateLookup = readArray(reader);
        header.textureWeightLookup = readArray(reader);
        header.textureTransformLookup = readArray(reader);

        header.boundingBox = readBoundingBox(reader);

        header.boundingSphereRadius =
            reader.read<float>().value();

        header.collisionBox = readBoundingBox(reader);

        header.collisionSphereRadius =
            reader.read<float>().value();

        header.collisionIndices = readArray(reader);
        header.collisionVertices = readArray(reader);
        header.collisionNormals = readArray(reader);

        header.attachments = readArray(reader);
        header.attachmentLookup = readArray(reader);

        header.events = readArray(reader);
        header.lights = readArray(reader);

        header.cameras = readArray(reader);
        header.cameraLookup = readArray(reader);

        header.ribbonEmitters = readArray(reader);
        header.particleEmitters = readArray(reader);

        if (header.hasTextureCombinerCombos())
        {
            header.textureCombinerCombos =
                readArray(reader);
        }

        if (reader.position() != header.headerSize())
        {
            return core::Result<M2Header>::failure({
                core::ErrorCode::InvalidData,
                "Unexpected MD20 header parsing position.",
                reader.position()
                });
        }

        const auto arrayValidation =
            validateHeaderArrays(header, modelData);

        if (!arrayValidation)
        {
            return core::Result<M2Header>::failure(
                arrayValidation.error());
        }

        auto nameResult = readModelName(
            header.nameDescriptor,
            modelData);

        if (!nameResult)
        {
            return core::Result<M2Header>::failure(
                nameResult.error());
        }

        header.name = std::move(nameResult).value();

        return core::Result<M2Header>::success(
            std::move(header));
    }
}