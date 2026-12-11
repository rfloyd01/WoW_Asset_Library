#include <utility>

#include "M2Inspector.h"

#include <array>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <span>
#include <string>
#include <fstream>
#include <limits>
#include <locale>
#include <vector>
#include <string_view>
#include <cstddef>
#include <unordered_set>

#include "wow/io/ArrayDescriptor.h"
#include "wow/core/Error.h"
#include "wow/io/BinaryFile.h"
#include "wow/io/BinaryReader.h"
#include "wow/formats/m2/M2Container.h"
#include "wow/formats/m2/M2ContainerParser.h"
#include "wow/formats/m2/M2Header.h"
#include "wow/formats/m2/M2HeaderParser.h"
#include "wow/formats/m2/M2Vertex.h"
#include "wow/formats/m2/M2VertexParser.h"
#include "wow/formats/m2/M2Material.h"
#include "wow/formats/m2/M2MaterialParser.h"
#include "wow/formats/m2/M2Texture.h"
#include "wow/formats/m2/M2TextureParser.h"
#include "wow/formats/m2/M2LookupParser.h"
#include "wow/assets/BlendMode.h"
#include "wow/assembly/M2MaterialResolver.h"
#include "wow/assets/TextureAddressMode.h"
#include "wow/assembly/M2TextureResolver.h"

namespace wow::tools
{
    namespace
    {
        using formats::m2::M2Container;
        using formats::m2::M2ContainerType;
        using formats::m2::M2ContainerParser;
        using formats::m2::M2Header;
        using formats::m2::M2HeaderParser;
        using formats::m2::M2Vertex;
        using formats::m2::M2VertexParser;
        using formats::m2::M2VertexRecordSize;
        using wow::io::ArrayDescriptor;

        void printError(const core::Error& error)
        {
            std::cerr
                << "Error: " << error.message << '\n'
                << "Error code: "
                << static_cast<std::uint32_t>(error.code)
                << '\n';

            if (error.offset.has_value())
            {
                std::cerr
                    << "Byte offset: "
                    << error.offset.value()
                    << " (0x"
                    << std::hex
                    << error.offset.value()
                    << std::dec
                    << ")\n";
            }
        }

        void printFileIds(
            const char* label,
            std::span<const std::uint32_t> ids)
        {
            std::cout << label << ": ";

            if (ids.empty())
            {
                std::cout << "None\n";
                return;
            }

            std::cout
                << ids.size()
                << '\n';

            for (std::size_t i = 0; i < ids.size(); ++i)
            {
                std::cout
                    << "  [" << i << "] "
                    << ids[i]
                    << '\n';
            }
        }

        void printContainerInfo(
            const M2Container& container)
        {
            const auto typeName =
                container.type() == M2ContainerType::Chunked
                ? "Chunked (MD21)"
                : "Legacy (MD20)";

            std::cout
                << "Container type: " << typeName << '\n'
                << "File size:      "
                << container.dataSize() << " bytes\n"
                << "Model offset:   "
                << container.modelOffset() << '\n'
                << "Model size:     "
                << container.modelSize() << " bytes\n";

            const io::BinaryReader modelReader{
                container.modelData()
            };

            const auto version =
                modelReader.readAt<std::uint32_t>(4);

            if (version)
            {
                std::cout
                    << "Model version:  "
                    << version.value()
                    << '\n';
            }
        }

        void printChunks(
            const M2Container& container)
        {
            const auto chunks = container.chunks();

            std::cout
                << "\n========================================\n"
                << "Chunk inventory\n"
                << "========================================\n\n";

            std::cout
                << "Total chunks: "
                << chunks.size()
                << "\n\n";

            if (chunks.empty())
            {
                std::cout
                    << "No top-level chunks "
                    << "(legacy container).\n";

                return;
            }

            std::cout
                << std::left
                << std::setw(10) << "ID"
                << std::setw(18) << "Header offset"
                << std::setw(18) << "Payload offset"
                << "Payload size\n";

            std::cout
                << std::string(60, '-')
                << '\n';

            for (const auto& chunk : chunks)
            {
                std::cout
                    << std::left
                    << std::setw(10)
                    << chunk.id.toString()
                    << std::setw(18)
                    << chunk.headerOffset
                    << std::setw(18)
                    << chunk.payloadOffset
                    << chunk.payloadSize
                    << '\n';
            }
        }

        void printDependencies(
            const M2Container& container)
        {
            std::cout
                << "\n========================================\n"
                << "External dependencies\n"
                << "========================================\n\n";

            printFileIds(
                "Skin FileDataIDs",
                container.skinFileIds());

            std::cout << '\n';

            printFileIds(
                "Texture FileDataIDs",
                container.textureFileIds());

            std::cout << '\n';

            printFileIds(
                "Bone FileDataIDs",
                container.boneFileIds());

            std::cout << '\n';

            const auto skeletonId =
                container.skeletonFileId();

            std::cout << "Skeleton FileDataID: ";

            if (skeletonId.has_value())
            {
                std::cout << skeletonId.value();
            }
            else
            {
                std::cout << "None";
            }

            std::cout << "\n\n";

            const auto animations =
                container.animationReferences();

            std::cout << "Animation references: ";

            if (animations.empty())
            {
                std::cout << "None\n";
                return;
            }

            std::cout
                << animations.size()
                << "\n\n";

            std::cout
                << std::left
                << std::setw(10) << "Index"
                << std::setw(16) << "Animation ID"
                << std::setw(16) << "Variation ID"
                << "FileDataID\n";

            std::cout
                << std::string(56, '-')
                << '\n';

            for (std::size_t i = 0;
                i < animations.size();
                ++i)
            {
                const auto& reference = animations[i];

                std::cout
                    << std::left
                    << std::setw(10) << i
                    << std::setw(16)
                    << reference.animationId
                    << std::setw(16)
                    << reference.variationId
                    << reference.fileDataId
                    << '\n';
            }
        }

        void printHeaderInfo(const M2Header& header)
        {
            std::cout
                << "\n========================================\n"
                << "MD20 model header\n"
                << "========================================\n\n";

            std::cout
                << "Model name:         " << header.name << '\n'
                << "Model version:      " << header.version << '\n'
                << "Header size:        " << header.headerSize()
                << " bytes\n"
                << "Global flags:       0x"
                << std::hex << header.globalFlags
                << std::dec << '\n'
                << "Skin profiles:      "
                << header.skinProfileCount << '\n'
                << "Texture combiners:  "
                << (header.hasTextureCombinerCombos()
                    ? "Present" : "Absent")
                << '\n';
        }

        void printArrayDescriptors(const M2Header& header)
        {
            struct ArrayInfo
            {
                const char* name;
                const ArrayDescriptor& array;
            };

            const std::array arrays{
                ArrayInfo{"Name", header.nameDescriptor},
                ArrayInfo{"Global sequences", header.globalSequences},
                ArrayInfo{"Animations", header.animations},
                ArrayInfo{"Animation lookup", header.animationLookup},
                ArrayInfo{"Bones", header.bones},
                ArrayInfo{"Key bone lookup", header.keyBoneLookup},
                ArrayInfo{"Vertices", header.vertices},
                ArrayInfo{"Colors", header.colors},
                ArrayInfo{"Textures", header.textures},
                ArrayInfo{"Texture weights", header.textureWeights},
                ArrayInfo{"Texture transforms", header.textureTransforms},
                ArrayInfo{"Replaceable texture lookup", header.replaceableTextureLookup},
                ArrayInfo{"Materials", header.materials},
                ArrayInfo{"Bone lookup", header.boneLookup},
                ArrayInfo{"Texture lookup", header.textureLookup},
                ArrayInfo{"Texture coordinate lookup", header.textureCoordinateLookup},
                ArrayInfo{"Texture weight lookup", header.textureWeightLookup},
                ArrayInfo{"Texture transform lookup", header.textureTransformLookup},
                ArrayInfo{"Collision indices", header.collisionIndices},
                ArrayInfo{"Collision vertices", header.collisionVertices},
                ArrayInfo{"Collision normals", header.collisionNormals},
                ArrayInfo{"Attachments", header.attachments},
                ArrayInfo{"Attachment lookup", header.attachmentLookup},
                ArrayInfo{"Events", header.events},
                ArrayInfo{"Lights", header.lights},
                ArrayInfo{"Cameras", header.cameras},
                ArrayInfo{"Camera lookup", header.cameraLookup},
                ArrayInfo{"Ribbon emitters", header.ribbonEmitters},
                ArrayInfo{"Particle emitters", header.particleEmitters}
            };

            std::cout
                << "\n========================================\n"
                << "MD20 array descriptors\n"
                << "========================================\n\n";

            std::cout
                << std::left
                << std::setw(32) << "Array"
                << std::right
                << std::setw(12) << "Count"
                << std::setw(12) << "Offset"
                << '\n';

            std::cout << std::string(56, '-') << '\n';

            const auto printArray = [](
                const char* name,
                const ArrayDescriptor& array)
                {
                    std::cout
                        << std::left
                        << std::setw(32) << name
                        << std::right
                        << std::setw(12) << array.count
                        << std::setw(12) << array.offset
                        << '\n';
                };

            for (const auto& info : arrays)
            {
                printArray(info.name, info.array);
            }

            if (header.textureCombinerCombos)
            {
                printArray(
                    "Texture combiner combos",
                    header.textureCombinerCombos.value());
            }
        }

        void printVector3(const math::Vector3& vector)
        {
            std::cout
                << '('
                << vector.x << ", "
                << vector.y << ", "
                << vector.z << ')';
        }

        void printBoundingVolumes(const M2Header& header)
        {
            std::cout
                << "\n========================================\n"
                << "Bounding volumes\n"
                << "========================================\n\n";

            const auto previousFlags = std::cout.flags();
            const auto previousPrecision = std::cout.precision();

            std::cout
                << std::fixed
                << std::setprecision(9);

            std::cout << "Bounding box:\n";

            std::cout << "  Min:    ";
            printVector3(header.boundingBox.min);
            std::cout << '\n';

            std::cout << "  Max:    ";
            printVector3(header.boundingBox.max);
            std::cout << '\n';

            std::cout
                << "  Radius: "
                << header.boundingSphereRadius
                << "\n\n";

            std::cout << "Collision box:\n";

            std::cout << "  Min:    ";
            printVector3(header.collisionBox.min);
            std::cout << '\n';

            std::cout << "  Max:    ";
            printVector3(header.collisionBox.max);
            std::cout << '\n';

            std::cout
                << "  Radius: "
                << header.collisionSphereRadius
                << '\n';

            std::cout.flags(previousFlags);
            std::cout.precision(previousPrecision);
        }

        void printVertexInfo(
            std::span<const M2Vertex> vertices)
        {
            std::cout
                << "\n========================================\n"
                << "M2 vertex data\n"
                << "========================================\n\n";

            std::cout
                << "Decoded vertices:    "
                << vertices.size() << '\n'
                << "Native record size:  "
                << M2VertexRecordSize << " bytes\n"
                << "Native data size:    "
                << vertices.size() * M2VertexRecordSize
                << " bytes\n";

            if (vertices.empty())
            {
                return;
            }

            const auto previousFlags = std::cout.flags();
            const auto previousPrecision = std::cout.precision();

            std::cout
                << std::fixed
                << std::setprecision(9);

            const auto& vertex = vertices.front();

            std::cout << "\nFirst vertex:\n";

            std::cout << "  Position:     ";
            printVector3(vertex.position);
            std::cout << '\n';

            std::cout << "  Normal:       ";
            printVector3(vertex.normal);
            std::cout << '\n';

            std::cout << "  Bone weights: ";

            for (const auto weight : vertex.boneWeights)
            {
                std::cout
                    << static_cast<unsigned int>(weight)
                    << ' ';
            }

            std::cout << '\n';

            std::cout << "  Bone indices: ";

            for (const auto index : vertex.boneIndices)
            {
                std::cout
                    << static_cast<unsigned int>(index)
                    << ' ';
            }

            std::cout << '\n';

            for (std::size_t i = 0;
                i < vertex.textureCoordinates.size();
                ++i)
            {
                const auto& uv =
                    vertex.textureCoordinates[i];

                std::cout
                    << "  UV" << i << ":          "
                    << '(' << uv.x << ", " << uv.y << ')'
                    << '\n';
            }

            std::cout.flags(previousFlags);
            std::cout.precision(previousPrecision);
        }

        core::Result<void> exportVerticesCsv(
            const std::filesystem::path& outputPath,
            std::span<const M2Vertex> vertices)
        {
            std::ofstream output{
                outputPath,
                std::ios::out | std::ios::trunc
            };

            if (!output)
            {
                return core::Result<void>::failure({
                    core::ErrorCode::FileOpenFailed,
                    "Failed to open vertex CSV: " +
                        outputPath.string(),
                    std::nullopt
                    });
            }

            output.imbue(std::locale::classic());

            output << std::setprecision(
                std::numeric_limits<float>::max_digits10);

            output
                << "index,"
                << "px,py,pz,"
                << "nx,ny,nz,"
                << "w0,w1,w2,w3,"
                << "b0,b1,b2,b3,"
                << "u0,v0,u1,v1\n";

            for (std::size_t i = 0;
                i < vertices.size();
                ++i)
            {
                const auto& vertex = vertices[i];

                output
                    << i
                    << ',' << vertex.position.x
                    << ',' << vertex.position.y
                    << ',' << vertex.position.z
                    << ',' << vertex.normal.x
                    << ',' << vertex.normal.y
                    << ',' << vertex.normal.z;

                for (const auto weight : vertex.boneWeights)
                {
                    output
                        << ','
                        << static_cast<unsigned int>(weight);
                }

                for (const auto index : vertex.boneIndices)
                {
                    output
                        << ','
                        << static_cast<unsigned int>(index);
                }

                for (const auto& uv : vertex.textureCoordinates)
                {
                    output
                        << ',' << uv.x
                        << ',' << uv.y;
                }

                output << '\n';
            }

            output.close();

            if (!output)
            {
                return core::Result<void>::failure({
                    core::ErrorCode::FileWriteFailed,
                    "Failed to write vertex CSV: " +
                        outputPath.string(),
                    std::nullopt
                    });
            }

            return core::Result<void>::success();
        }

        void printMaterialInfo(
            std::span<const formats::m2::M2Material> materials)
        {
            std::cout
                << "\n========================================\n"
                << "M2 decoded materials\n"
                << "========================================\n\n"
                << "Decoded materials: "
                << materials.size() << "\n\n";

            const auto oldFlags = std::cout.flags();
            const auto oldFill = std::cout.fill();

            for (std::size_t i = 0; i < materials.size(); ++i)
            {
                const auto& material = materials[i];

                std::cout
                    << std::dec
                    << "Material index: " << i << '\n'

                    << "Flags:          "
                    << material.flags
                    << " (0x"
                    << std::hex
                    << std::setw(4)
                    << std::setfill('0')
                    << material.flags
                    << std::dec
                    << std::setfill(' ')
                    << ")\n"

                    << "Blending mode:  "
                    << material.blendingMode
                    << "\n\n";

                if (i + 1 < materials.size())
                {
                    std::cout
                        << "----------------------------------------\n\n";
                }
            }

            std::cout.flags(oldFlags);
            std::cout.fill(oldFill);
        }

        void printTextureInfo(
            std::span<const formats::m2::M2Texture> textures)
        {
            std::cout
                << "\n========================================\n"
                << "M2 decoded textures\n"
                << "========================================\n\n"
                << "Decoded textures: "
                << textures.size() << "\n\n";

            const auto oldFlags = std::cout.flags();
            const auto oldFill = std::cout.fill();

            for (std::size_t i = 0; i < textures.size(); ++i)
            {
                const auto& texture = textures[i];

                std::cout
                    << std::dec
                    << "Texture index:   " << i << '\n'

                    << "Type:            "
                    << texture.type << '\n'

                    << "Flags:           "
                    << texture.flags
                    << " (0x"
                    << std::hex
                    << std::setw(8)
                    << std::setfill('0')
                    << texture.flags
                    << std::dec
                    << std::setfill(' ')
                    << ")\n"

                    << "Filename length: "
                    << texture.filenameDescriptor.count << '\n'

                    << "Filename offset: "
                    << texture.filenameDescriptor.offset << '\n'

                    << "Filename:        ";

                if (texture.filename.empty())
                {
                    std::cout << "(None)";
                }
                else
                {
                    std::cout << texture.filename;
                }

                std::cout << "\n\n";

                if (i + 1 < textures.size())
                {
                    std::cout
                        << "----------------------------------------\n\n";
                }
            }

            std::cout.flags(oldFlags);
            std::cout.fill(oldFill);
        }

        void printTextureReferences(
            std::span<const formats::m2::M2Texture> textures,
            std::span<const std::uint32_t> textureFileIds)
        {
            const auto oldFlags = std::cout.flags();
            const auto oldFill = std::cout.fill();

            std::cout
                << std::dec
                << std::setfill(' ')
                << "\n========================================\n"
                << "M2 texture references\n"
                << "========================================\n\n"

                << "Texture descriptors: "
                << textures.size() << '\n'

                << "TXID entries:        "
                << textureFileIds.size() << "\n\n";

            std::cout
                << std::left
                << std::setw(10) << "Index"
                << std::setw(10) << "Type"
                << std::setw(15) << "FileDataID"
                << "Filename\n"

                << "----------------------------------------"
                << "--------------------\n";

            std::size_t fileIdReferences = 0;
            std::size_t filenameReferences = 0;
            std::size_t missingReferences = 0;

            for (std::size_t i = 0; i < textures.size(); ++i)
            {
                const auto& texture = textures[i];

                const bool hasFileId =
                    i < textureFileIds.size()
                    && textureFileIds[i] != 0;

                const bool hasFilename =
                    !texture.filename.empty();

                std::cout
                    << std::setw(10) << i
                    << std::setw(10) << texture.type;

                if (hasFileId)
                {
                    std::cout
                        << std::setw(15)
                        << textureFileIds[i];

                    ++fileIdReferences;
                }
                else
                {
                    std::cout
                        << std::setw(15) << "-";
                }

                if (hasFilename)
                {
                    std::cout << texture.filename;

                    ++filenameReferences;
                }
                else
                {
                    std::cout << "-";
                }

                std::cout << '\n';

                if (!hasFileId && !hasFilename)
                {
                    ++missingReferences;
                }
            }

            std::cout
                << std::right
                << "\nDescriptors with FileDataID: "
                << fileIdReferences << '\n'

                << "Descriptors with filename:   "
                << filenameReferences << '\n'

                << "Descriptors with neither:    "
                << missingReferences << '\n';

            if (!textureFileIds.empty()
                && textureFileIds.size() != textures.size())
            {
                std::cout
                    << "\nWARNING: Texture descriptor count "
                    << "and TXID entry count differ.\n";
            }

            std::cout.flags(oldFlags);
            std::cout.fill(oldFill);
        }

        bool inspectLookup(
            std::string_view name,
            std::span<const std::byte> modelData,
            const wow::io::ArrayDescriptor& descriptor)
        {
            const auto result =
                formats::m2::M2LookupParser::parse(
                    modelData,
                    descriptor);

            std::cout
                << name << '\n'
                << "----------------------------------------\n"

                << "Count:  "
                << descriptor.count << '\n'

                << "Offset: "
                << descriptor.offset << '\n';

            if (!result)
            {
                printError(result.error());

                std::cerr
                    << "Failed to decode lookup: "
                    << name << '\n';

                return false;
            }

            const auto& entries = result.value();

            if (entries.empty())
            {
                std::cout << "Entries: (Empty)\n\n";

                return true;
            }

            const auto oldFlags = std::cout.flags();
            const auto oldFill = std::cout.fill();

            std::cout
                << "\n"
                << std::left
                << std::setw(12) << "Index"
                << std::setw(12) << "Decimal"
                << "Hexadecimal\n";

            for (std::size_t i = 0; i < entries.size(); ++i)
            {
                std::cout
                    << std::dec
                    << std::left
                    << std::setw(12) << i
                    << std::setw(12) << entries[i]

                    << "0x"
                    << std::right
                    << std::hex
                    << std::setw(4)
                    << std::setfill('0')
                    << entries[i]

                    << std::setfill(' ')
                    << '\n';
            }

            std::cout.flags(oldFlags);
            std::cout.fill(oldFill);

            std::cout << '\n';

            return true;
        }

        bool inspectLookups(
            std::span<const std::byte> modelData,
            const formats::m2::M2Header& header)
        {
            struct LookupInfo
            {
                std::string_view name;

                const wow::io::ArrayDescriptor& descriptor;
            };

            const LookupInfo lookups[] =
            {
                {
                    "Animation lookup",
                    header.animationLookup
                },
                {
                    "Key bone lookup",
                    header.keyBoneLookup
                },
                {
                    "Replaceable texture lookup",
                    header.replaceableTextureLookup
                },
                {
                    "Bone lookup",
                    header.boneLookup
                },
                {
                    "Texture lookup",
                    header.textureLookup
                },
                {
                    "Texture coordinate lookup",
                    header.textureCoordinateLookup
                },
                {
                    "Texture weight lookup",
                    header.textureWeightLookup
                },
                {
                    "Texture transform lookup",
                    header.textureTransformLookup
                },
                {
                    "Attachment lookup",
                    header.attachmentLookup
                },
                {
                    "Camera lookup",
                    header.cameraLookup
                }
            };

            std::cout
                << "\n========================================\n"
                << "M2 decoded lookup tables\n"
                << "========================================\n\n";

            std::size_t successfulLookups = 0;
            std::size_t failedLookups = 0;
            std::size_t totalEntries = 0;

            for (const auto& lookup : lookups)
            {
                if (inspectLookup(
                    lookup.name,
                    modelData,
                    lookup.descriptor))
                {
                    ++successfulLookups;

                    totalEntries += lookup.descriptor.count;
                }
                else
                {
                    ++failedLookups;
                }
            }

            std::cout
                << "========================================\n"
                << "M2 lookup summary\n"
                << "========================================\n"

                << "Successful lookups: "
                << successfulLookups << '\n'

                << "Failed lookups:     "
                << failedLookups << '\n'

                << "Total entries:      "
                << totalEntries << "\n\n";

            return failedLookups == 0;
        }

        constexpr std::string_view blendModeName(
            assets::BlendMode mode) noexcept
        {
            switch (mode)
            {
            case assets::BlendMode::Opaque:
                return "Opaque";

            case assets::BlendMode::Masked:
                return "Masked";

            case assets::BlendMode::AlphaBlend:
                return "AlphaBlend";

            case assets::BlendMode::Additive:
                return "Additive";

            case assets::BlendMode::AlphaAdditive:
                return "AlphaAdditive";

            case assets::BlendMode::Modulate:
                return "Modulate";

            case assets::BlendMode::Modulate2x:
                return "Modulate2x";

            case assets::BlendMode::BlendAdd:
                return "BlendAdd";

            case assets::BlendMode::Unknown:
            default:
                return "Unknown";
            }
        }

        void printResolvedMaterialInfo(
            std::span<const formats::m2::M2Material> materials)
        {
            std::cout
                << "\n========================================\n"
                << "Resolved material states\n"
                << "========================================\n\n";

            std::cout
                << "Material count: "
                << materials.size()
                << "\n\n";

            std::size_t fullyResolvedCount = 0;
            std::size_t partiallyResolvedCount = 0;
            std::size_t unknownBlendModeCount = 0;
            std::size_t unknownFlagCount = 0;

            const auto originalFlags = std::cout.flags();
            const auto originalFill = std::cout.fill();

            for (std::size_t i = 0; i < materials.size(); ++i)
            {
                const auto resolved =
                    assembly::M2MaterialResolver::resolve(
                        materials[i]);

                const auto& state = resolved.state;
                const auto& native = resolved.nativeMaterial;

                std::cout
                    << "Material " << i << '\n'
                    << "----------------------------------------\n";

                std::cout
                    << "Native flags:          0x"
                    << std::hex
                    << std::uppercase
                    << std::setfill('0')
                    << std::setw(4)
                    << native.flags
                    << std::dec
                    << std::setfill(' ')
                    << '\n';

                std::cout
                    << "Native blending mode:  "
                    << native.blendingMode
                    << '\n';

                std::cout
                    << "Resolved blend mode:   "
                    << blendModeName(state.blendMode)
                    << '\n';

                std::cout
                    << "Two-sided:             "
                    << (state.twoSided ? "Yes" : "No")
                    << '\n';

                std::cout
                    << "Unlit:                 "
                    << (state.unlit ? "Yes" : "No")
                    << '\n';

                std::cout
                    << "Depth test:            "
                    << (state.depthTest ? "Enabled" : "Disabled")
                    << '\n';

                std::cout
                    << "Depth write flag:      "
                    << (state.depthWrite ? "Enabled" : "Disabled")
                    << '\n';

                if (state.hasKnownBlendMode())
                {
                    std::cout
                        << "Alpha test:            "
                        << (state.usesAlphaTest() ? "Yes" : "No")
                        << '\n';

                    std::cout
                        << "Framebuffer blending:  "
                        << (state.usesFramebufferBlending()
                            ? "Yes"
                            : "No")
                        << '\n';
                }
                else
                {
                    std::cout
                        << "Alpha test:            Unknown\n"
                        << "Framebuffer blending:  Unknown\n";
                }

                std::cout
                    << "Unknown flags:         0x"
                    << std::hex
                    << std::uppercase
                    << std::setfill('0')
                    << std::setw(4)
                    << resolved.unknownFlags
                    << std::dec
                    << std::setfill(' ')
                    << '\n';

                std::cout
                    << "Resolution status:     "
                    << (resolved.isFullyResolved()
                        ? "Fully resolved"
                        : "Partially resolved")
                    << "\n\n";

                if (resolved.isFullyResolved())
                {
                    ++fullyResolvedCount;
                }
                else
                {
                    ++partiallyResolvedCount;
                }

                if (!state.hasKnownBlendMode())
                {
                    ++unknownBlendModeCount;
                }

                if (resolved.hasUnknownFlags())
                {
                    ++unknownFlagCount;
                }
            }

            std::cout.flags(originalFlags);
            std::cout.fill(originalFill);

            std::cout
                << "========================================\n"
                << "Material resolution summary\n"
                << "========================================\n\n";

            std::cout
                << "Total materials:             "
                << materials.size()
                << '\n'
                << "Fully resolved:              "
                << fullyResolvedCount
                << '\n'
                << "Partially resolved:          "
                << partiallyResolvedCount
                << '\n'
                << "Unknown blending modes:      "
                << unknownBlendModeCount
                << '\n'
                << "Materials with unknown flags: "
                << unknownFlagCount
                << '\n';

            std::cout
                << "\nMaterial resolution: "
                << (partiallyResolvedCount == 0
                    ? "COMPLETE"
                    : "PARTIAL")
                << '\n';
        }

        constexpr std::string_view textureAddressModeName(
            assets::TextureAddressMode mode) noexcept
        {
            switch (mode)
            {
            case assets::TextureAddressMode::Clamp:
                return "Clamp";

            case assets::TextureAddressMode::Repeat:
                return "Repeat";

            default:
                return "Unknown";
            }
        }

        void printResolvedTextureInfo(
            std::span<const assembly::ResolvedM2Texture> textures)
        {
            std::cout
                << "\n========================================\n"
                << "Resolved texture references\n"
                << "========================================\n\n";

            std::cout
                << "Texture count: "
                << textures.size()
                << "\n\n";

            std::size_t fullyResolvedCount = 0;
            std::size_t partiallyResolvedCount = 0;

            std::size_t fileDataIdCount = 0;
            std::size_t filenameCount = 0;
            std::size_t missingIdentityCount = 0;

            std::size_t replaceableCount = 0;
            std::size_t unknownFlagCount = 0;

            std::unordered_set<std::uint32_t> uniqueFileDataIds;

            const auto originalFlags = std::cout.flags();
            const auto originalFill = std::cout.fill();

            for (std::size_t i = 0; i < textures.size(); ++i)
            {
                const auto& resolved = textures[i];

                const auto& native = resolved.nativeTexture;
                const auto& reference = resolved.reference;
                const auto& sampler = resolved.sampler;

                std::cout
                    << "Texture " << i << '\n'
                    << "----------------------------------------\n";

                std::cout
                    << "Native type:           "
                    << native.type
                    << '\n';

                std::cout
                    << "Native flags:          0x"
                    << std::hex
                    << std::uppercase
                    << std::setfill('0')
                    << std::setw(8)
                    << native.flags
                    << std::dec
                    << std::setfill(' ')
                    << '\n';

                std::cout << "Native TXID:           ";

                if (resolved.nativeFileDataId.has_value())
                {
                    std::cout << resolved.nativeFileDataId.value();
                }
                else
                {
                    std::cout << "Absent";
                }

                std::cout << '\n';

                std::cout
                    << "Native filename:       "
                    << (native.filename.empty()
                        ? "(none)"
                        : native.filename)
                    << '\n';

                std::cout << "Resolved FileDataID:   ";

                if (reference.hasFileDataId())
                {
                    std::cout << reference.fileDataId.value();
                }
                else
                {
                    std::cout << "(none)";
                }

                std::cout << '\n';

                std::cout
                    << "Resolved filename:     "
                    << (reference.hasFilename()
                        ? reference.filename
                        : "(none)")
                    << '\n';

                std::cout
                    << "Resource identity:     "
                    << (reference.hasIdentity()
                        ? "Available"
                        : "Missing")
                    << '\n';

                std::cout
                    << "U addressing:          "
                    << textureAddressModeName(sampler.addressU)
                    << '\n';

                std::cout
                    << "V addressing:          "
                    << textureAddressModeName(sampler.addressV)
                    << '\n';

                std::cout
                    << "Replaceable:           "
                    << (resolved.isReplaceable() ? "Yes" : "No")
                    << '\n';

                std::cout
                    << "Unknown flags:         0x"
                    << std::hex
                    << std::uppercase
                    << std::setfill('0')
                    << std::setw(8)
                    << resolved.unknownFlags
                    << std::dec
                    << std::setfill(' ')
                    << '\n';

                std::cout
                    << "Resolution status:     "
                    << (resolved.isFullyResolved()
                        ? "Fully resolved"
                        : "Partially resolved")
                    << "\n\n";

                // Collect summary statistics.

                if (resolved.isFullyResolved())
                {
                    ++fullyResolvedCount;
                }
                else
                {
                    ++partiallyResolvedCount;
                }

                if (reference.hasFileDataId())
                {
                    ++fileDataIdCount;

                    uniqueFileDataIds.insert(
                        reference.fileDataId.value());
                }

                if (reference.hasFilename())
                {
                    ++filenameCount;
                }

                if (!reference.hasIdentity())
                {
                    ++missingIdentityCount;
                }

                if (resolved.isReplaceable())
                {
                    ++replaceableCount;
                }

                if (resolved.hasUnknownFlags())
                {
                    ++unknownFlagCount;
                }
            }

            std::cout.flags(originalFlags);
            std::cout.fill(originalFill);

            std::cout
                << "========================================\n"
                << "Texture resolution summary\n"
                << "========================================\n\n";

            std::cout
                << "Total textures:              "
                << textures.size()
                << '\n'
                << "Fully resolved:              "
                << fullyResolvedCount
                << '\n'
                << "Partially resolved:          "
                << partiallyResolvedCount
                << '\n'
                << "Textures with FileDataID:    "
                << fileDataIdCount
                << '\n'
                << "Unique FileDataIDs:          "
                << uniqueFileDataIds.size()
                << '\n'
                << "Repeated FileDataID entries: "
                << fileDataIdCount - uniqueFileDataIds.size()
                << '\n'
                << "Textures with filename:      "
                << filenameCount
                << '\n'
                << "Textures missing identity:   "
                << missingIdentityCount
                << '\n'
                << "Replaceable textures:        "
                << replaceableCount
                << '\n'
                << "Textures with unknown flags: "
                << unknownFlagCount
                << '\n';

            std::cout
                << "\nTexture resolution: "
                << (partiallyResolvedCount == 0
                    ? "COMPLETE"
                    : "PARTIAL")
                << '\n';
        }
    }

    int runM2Inspector(
        const std::filesystem::path& path)
    {
        std::cout
            << "WoW M2 Inspector\n"
            << "----------------\n\n"
            << "File: "
            << path.string()
            << "\n\n";

        auto fileResult =
            io::BinaryFile::load(path);

        if (!fileResult)
        {
            printError(fileResult.error());

            std::cerr
                << "\nFile loading: FAILED\n";

            return 1;
        }

        const auto containerResult =
            M2ContainerParser::parseOwned(
                std::move(fileResult).value().releaseData());

        if (!containerResult)
        {
            printError(containerResult.error());

            std::cerr
                << "\nContainer validation: FAILED\n";

            return 1;
        }

        const auto& container =
            containerResult.value();

        printContainerInfo(container);
        printChunks(container);
        printDependencies(container);

        std::cout
            << "\n========================================\n"
            << "Container validation: PASSED\n"
            << "========================================\n";

        const auto headerResult =
            M2HeaderParser::parse(container.modelData());

        if (!headerResult)
        {
            printError(headerResult.error());

            std::cerr
                << "\nError offsets above are relative "
                << "to the MD20 payload.\n"
                << "Header validation: FAILED\n";

            return 1;
        }

        const auto& header = headerResult.value();

        printHeaderInfo(header);
        printArrayDescriptors(header);
        printBoundingVolumes(header);

        std::cout
            << "\n========================================\n"
            << "Header validation: PASSED\n"
            << "========================================\n";

        const auto vertexResult =
            M2VertexParser::parse(
                container.modelData(),
                header.vertices);

        if (!vertexResult)
        {
            printError(vertexResult.error());

            std::cerr
                << "\nError offsets above are relative "
                << "to the MD20 payload.\n"
                << "Vertex parsing: FAILED\n";

            return 1;
        }

        const auto& vertices = vertexResult.value();

        printVertexInfo(vertices);

        std::cout
            << "\n========================================\n"
            << "Vertex parsing: PASSED\n"
            << "========================================\n";

        const auto materialResult =
            formats::m2::M2MaterialParser::parse(
                container.modelData(),
                header.materials);

        if (!materialResult)
        {
            printError(materialResult.error());

            std::cerr
                << "Error offset is relative to the "
                << "beginning of the MD20 payload.\n"
                << "M2 material parsing: FAILED\n";

            return 1;
        }

        printResolvedMaterialInfo(materialResult.value());

        const auto& materials = materialResult.value();

        printMaterialInfo(materials);

        std::cout
            << "========================================\n"
            << "M2 material parsing: PASSED\n"
            << "========================================\n";

        const auto textureResult =
            formats::m2::M2TextureParser::parse(
                container.modelData(),
                header.textures);

        if (!textureResult)
        {
            printError(textureResult.error());

            std::cerr
                << "Error offset is relative to the "
                << "beginning of the MD20 payload.\n"
                << "M2 texture parsing: FAILED\n";

            return 1;
        }

        auto resolvedTextureResult =
            assembly::M2TextureResolver::resolveAll(
                textureResult.value(),
                container.textureFileIds());

        if (!resolvedTextureResult)
        {
            printError(resolvedTextureResult.error());

            std::cerr
                << "M2 texture resolution\n"
                << "M2 texture resolution: FAILED\n";

            return 1;
        }

        printResolvedTextureInfo(
            resolvedTextureResult.value());

        const auto& textures = textureResult.value();

        printTextureInfo(textures);

        std::cout
            << "========================================\n"
            << "M2 texture parsing: PASSED\n"
            << "========================================\n";

        printTextureReferences(
            textures,
            container.textureFileIds());

        if (!inspectLookups(
            container.modelData(),
            header))
        {
            std::cerr
                << "Error offsets are relative to the "
                << "beginning of the MD20 payload.\n"
                << "M2 lookup parsing: FAILED\n";

            return 1;
        }

        std::cout
            << "========================================\n"
            << "M2 lookup parsing: PASSED\n"
            << "========================================\n";

        auto csvPath = path;

        csvPath.replace_extension(".vertices.csv");

        const auto exportResult =
            exportVerticesCsv(csvPath, vertices);

        if (!exportResult)
        {
            printError(exportResult.error());

            std::cerr
                << "\nVertex CSV export: FAILED\n";

            return 1;
        }

        std::cout
            << "\nVertex CSV export: PASSED\n"
            << "Output: " << csvPath.string()
            << '\n';

        return 0;
    }
}