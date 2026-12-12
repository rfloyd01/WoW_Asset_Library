#include "wow/assets/PreviewPolicy.h"
#include "ModelInspector.h"

#include <cstddef>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <limits>
#include <string_view>

#include "wow/assets/BlendMode.h"
#include "wow/assets/MaterialState.h"
#include "wow/assets/TextureReference.h"
#include "wow/assets/TextureSamplerState.h"
#include "wow/assets/TextureCoordinateBinding.h"
#include "wow/assets/TextureChannelUsage.h"
#include "wow/assets/TextureBinding.h"

#include "wow/math/Vector3.h"
#include "wow/math/BoundingBox.h"

#include "wow/assembly/ResolvedM2Model.h"
#include "wow/rendering/m2/M2ShaderNames.h"

#include "wow/loaders/M2ModelLoader.h"

namespace wow::tools
{
    namespace
    {
        constexpr std::string_view yesNo(
            bool value) noexcept
        {
            return value ? "Yes" : "No";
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

            default:
                return "Unknown";
            }
        }

        constexpr std::string_view addressModeName(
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

        constexpr std::string_view coordinateSourceName(
            assets::TextureCoordinateSource source) noexcept
        {
            switch (source)
            {
            case assets::TextureCoordinateSource::ConstantZero:
                return "ConstantZero";

            case assets::TextureCoordinateSource::UV0:
                return "UV0";

            case assets::TextureCoordinateSource::UV1:
                return "UV1";

            case assets::TextureCoordinateSource::Environment:
                return "Environment";

            default:
                return "Unknown";
            }
        }

        constexpr std::string_view transformSlotName(
            assets::TextureTransformSlot slot) noexcept
        {
            switch (slot)
            {
            case assets::TextureTransformSlot::None:
                return "None";

            case assets::TextureTransformSlot::First:
                return "First";

            case assets::TextureTransformSlot::Second:
                return "Second";

            default:
                return "Unknown";
            }
        }

        constexpr std::string_view channelUsageName(
            const assets::TextureChannelUsage& usage) noexcept
        {
            if (usage.rgb && usage.alpha)
            {
                return "RGB + Alpha";
            }

            if (usage.rgb)
            {
                return "RGB";
            }

            if (usage.alpha)
            {
                return "Alpha";
            }

            return "None";
        }

        void printHeading(std::string_view heading)
        {
            std::cout
                << "\n"
                << "========================================\n"
                << heading << '\n'
                << "========================================\n";
        }

        void printVector(const math::Vector3& vector)
        {
            std::cout
                << "("
                << vector.x << ", "
                << vector.y << ", "
                << vector.z
                << ")";
        }

        void printBoundingBox(
            const math::BoundingBox& bounds)
        {
            std::cout << "  Minimum: ";
            printVector(bounds.min);

            std::cout << "\n  Maximum: ";
            printVector(bounds.max);

            std::cout << '\n';
        }

        void printTextureReference(
            const assets::TextureReference& reference)
        {
            if (reference.hasFileDataId())
            {
                std::cout
                    << "FileDataID "
                    << *reference.fileDataId;

                if (reference.hasFilename())
                {
                    std::cout
                        << " (" << reference.filename << ")";
                }
            }
            else if (reference.hasFilename())
            {
                std::cout << reference.filename;
            }
            else
            {
                std::cout << "<Unresolved>";
            }
        }

        void printModelSummary(
            const assembly::ResolvedM2Model& resolved)
        {
            const auto& model = resolved.model;

            printHeading("MODEL SUMMARY");

            std::cout
                << "Name: "
                << model.name() << '\n'

                << "M2 version: "
                << resolved.nativeHeader.version << '\n'

                << "Skin profiles: "
                << resolved.nativeHeader.skinProfileCount << '\n'

                << "Vertices: "
                << model.vertexCount() << '\n'

                << "Indices: "
                << model.indexCount() << '\n'

                << "Triangles: "
                << model.triangleCount() << '\n'

                << "Mesh sections: "
                << model.sectionCount() << '\n'

                << "Material descriptors: "
                << resolved.materialCount() << '\n'

                << "Texture descriptors: "
                << resolved.textureCount() << '\n'

                << "Texture bindings: "
                << model.textureBindingCount() << '\n'

                << "Render batches: "
                << model.renderBatchCount() << '\n'

                << "Resolved batches: "
                << resolved.resolvedBatchCount() << '\n'

                << "Unresolved batches: "
                << resolved.unresolvedBatchCount() << '\n'

                << "Empty model: "
                << yesNo(model.empty()) << '\n';
        }

        void printGeometryInfo(
            const assembly::ResolvedM2Model& resolved)
        {
            printHeading("GEOMETRY");

            const auto previousPrecision =
                std::cout.precision();

            const auto previousFlags =
                std::cout.flags();

            std::cout
                << std::defaultfloat
                << std::setprecision(
                    std::numeric_limits<float>::max_digits10);

            std::cout << "Assembled bounding box:\n";

            printBoundingBox(
                resolved.model.boundingBox());

            std::cout << "\nNative bounding box:\n";

            printBoundingBox(
                resolved.nativeHeader.boundingBox);

            std::cout
                << "\nBounding box match: "
                << (resolved.boundsMatchNativeHeader()
                    ? "Exact"
                    : "Different")
                << '\n';

            std::cout
                << "Native bounding sphere radius: "
                << resolved.nativeHeader.boundingSphereRadius
                << '\n';

            std::cout << "\nNative collision bounding box:\n";

            printBoundingBox(
                resolved.nativeHeader.collisionBox);

            std::cout
                << "Native collision sphere radius: "
                << resolved.nativeHeader.collisionSphereRadius
                << '\n';

            std::cout
                << "\nNative collision vertices: "
                << resolved.nativeHeader.collisionVertices.count
                << '\n'

                << "Native collision indices: "
                << resolved.nativeHeader.collisionIndices.count
                << '\n'

                << "Native collision normals: "
                << resolved.nativeHeader.collisionNormals.count
                << '\n';

            std::cout.precision(previousPrecision);
            std::cout.flags(previousFlags);
        }

        void printSectionInfo(
            const assembly::ResolvedM2Model& resolved)
        {
            printHeading("MESH SECTIONS");

            const auto sections =
                resolved.model.sections();

            const auto batches =
                resolved.model.renderBatches();

            std::size_t totalSectionIndices = 0;
            std::size_t sectionsWithoutBatches = 0;
            std::size_t sectionsWithMultipleBatches = 0;

            for (std::size_t i = 0;
                i < sections.size();
                ++i)
            {
                const auto& section = sections[i];

                std::size_t batchCount = 0;

                for (const auto& batch : batches)
                {
                    if (batch.sectionIndex == i)
                    {
                        ++batchCount;
                    }
                }

                totalSectionIndices +=
                    section.indexCount;

                if (batchCount == 0)
                {
                    ++sectionsWithoutBatches;
                }

                if (batchCount > 1)
                {
                    ++sectionsWithMultipleBatches;
                }

                std::cout
                    << "\nSection " << i << '\n';

                if (i < resolved.nativeSubmeshes.size())
                {
                    const auto& native =
                        resolved.nativeSubmeshes[i];

                    std::cout
                        << "  Native submesh ID: "
                        << native.submeshId << '\n'

                        << "  Native level: "
                        << native.level << '\n'

                        << "  Native vertex start: "
                        << native.vertexStart << '\n'

                        << "  Native vertex count: "
                        << native.vertexCount << '\n';
                }

                std::cout
                    << "  First index: "
                    << section.firstIndex << '\n'

                    << "  Index count: "
                    << section.indexCount << '\n'

                    << "  Triangle count: "
                    << section.triangleCount() << '\n'

                    << "  Render batches: "
                    << batchCount << '\n';
            }

            std::cout
                << "\nSection summary:\n"

                << "  Total sections: "
                << sections.size() << '\n'

                << "  Sum of section index counts: "
                << totalSectionIndices << '\n'

                << "  Mesh index count: "
                << resolved.model.indexCount() << '\n'

                << "  Sections without batches: "
                << sectionsWithoutBatches << '\n'

                << "  Sections with multiple batches: "
                << sectionsWithMultipleBatches << '\n';
        }

        void printMaterialState(
            const assets::MaterialState& state)
        {
            std::cout
                << "  Blend mode: "
                << blendModeName(state.blendMode) << '\n'

                << "  Two-sided: "
                << yesNo(state.twoSided) << '\n'

                << "  Unlit: "
                << yesNo(state.unlit) << '\n'

                << "  Depth test: "
                << yesNo(state.depthTest) << '\n'

                << "  Depth write: "
                << yesNo(state.depthWrite) << '\n'

                << "  Uses alpha test: "
                << yesNo(state.usesAlphaTest()) << '\n'

                << "  Uses framebuffer blending: "
                << yesNo(state.usesFramebufferBlending())
                << '\n';
        }

        void printMaterialInfo(
            const assembly::ResolvedM2Model& resolved)
        {
            printHeading("MATERIALS");

            std::size_t fullyResolvedCount = 0;

            for (std::size_t i = 0;
                i < resolved.resolvedMaterials.size();
                ++i)
            {
                const auto& material =
                    resolved.resolvedMaterials[i];

                std::cout
                    << "\nMaterial " << i << '\n'

                    << "  Native flags: 0x"
                    << std::hex
                    << material.nativeMaterial.flags
                    << std::dec << '\n'

                    << "  Native blend mode: "
                    << material.nativeMaterial.blendingMode
                    << '\n';

                printMaterialState(material.state);

                std::cout
                    << "  Unknown flags: 0x"
                    << std::hex
                    << material.unknownFlags
                    << std::dec << '\n'

                    << "  Fully resolved: "
                    << yesNo(material.isFullyResolved())
                    << '\n';

                if (material.isFullyResolved())
                {
                    ++fullyResolvedCount;
                }
            }

            std::cout
                << "\nMaterial summary:\n"

                << "  Fully resolved: "
                << fullyResolvedCount << '\n'

                << "  Unresolved: "
                << resolved.materialCount()
                - fullyResolvedCount
                << '\n';
        }

        void printTextureInfo(
            const assembly::ResolvedM2Model& resolved)
        {
            printHeading("TEXTURES");

            std::size_t fullyResolvedCount = 0;
            std::size_t replaceableCount = 0;
            std::size_t missingIdentityCount = 0;

            for (std::size_t i = 0;
                i < resolved.resolvedTextures.size();
                ++i)
            {
                const auto& texture =
                    resolved.resolvedTextures[i];

                std::cout
                    << "\nTexture " << i << '\n'

                    << "  Native type: "
                    << texture.nativeTexture.type << '\n'

                    << "  Native flags: 0x"
                    << std::hex
                    << texture.nativeTexture.flags
                    << std::dec << '\n'

                    << "  Resource: ";

                printTextureReference(texture.reference);

                std::cout
                    << '\n'
                    << "  Native FileDataID: ";

                if (texture.nativeFileDataId.has_value())
                {
                    std::cout << *texture.nativeFileDataId;
                }
                else
                {
                    std::cout << "<Absent>";
                }

                std::cout
                    << '\n'

                    << "  Address U: "
                    << addressModeName(
                        texture.sampler.addressU)
                    << '\n'

                    << "  Address V: "
                    << addressModeName(
                        texture.sampler.addressV)
                    << '\n'

                    << "  Replaceable: "
                    << yesNo(texture.isReplaceable())
                    << '\n'

                    << "  Unknown flags: 0x"
                    << std::hex
                    << texture.unknownFlags
                    << std::dec << '\n'

                    << "  Fully resolved: "
                    << yesNo(texture.isFullyResolved())
                    << '\n';

                if (texture.isFullyResolved())
                {
                    ++fullyResolvedCount;
                }

                if (texture.isReplaceable())
                {
                    ++replaceableCount;
                }

                if (!texture.reference.hasIdentity())
                {
                    ++missingIdentityCount;
                }
            }

            std::cout
                << "\nTexture summary:\n"

                << "  Fully resolved: "
                << fullyResolvedCount << '\n'

                << "  Unresolved: "
                << resolved.textureCount()
                - fullyResolvedCount
                << '\n'

                << "  Replaceable textures: "
                << replaceableCount << '\n'

                << "  Missing resource identities: "
                << missingIdentityCount << '\n';
        }

        void printTextureBinding(
            const assets::TextureBinding& binding,
            const assets::Material& material)
        {
            std::cout
                << "\n    Texture slot "
                << binding.slot << '\n'

                << "      Resource: ";

            printTextureReference(binding.reference);

            std::cout
                << '\n'

                << "      Address U: "
                << addressModeName(
                    binding.sampler.addressU)
                << '\n'

                << "      Address V: "
                << addressModeName(
                    binding.sampler.addressV)
                << '\n'

                << "      Coordinate source: "
                << coordinateSourceName(
                    binding.coordinates.source)
                << '\n'

                << "      Transform slot: "
                << transformSlotName(
                    binding.coordinates.transformSlot)
                << '\n'

                << "      Diffuse usage: "
                << channelUsageName(
                    binding.diffuseUsage)
                << '\n'

                << "      Discard alpha usage: "
                << channelUsageName(
                    binding.discardAlphaUsage)
                << '\n'

                << "      Specular usage: "
                << channelUsageName(
                    binding.specularUsage)
                << '\n'

                << "      Effective preview usage: "
                << channelUsageName(
                    assets::PreviewPolicy::effectiveUsage(material, binding))
                << '\n'

                << "      Used by calculations: "
                << yesNo(binding.isUsedByCalculations())
                << '\n'

                << "      Used by preview: "
                << yesNo(assets::PreviewPolicy::effectiveUsage(material, binding).isUsed())
                << '\n';
        }

        void printRenderBatchInfo(
            const assembly::ResolvedM2Model& resolved)
        {
            printHeading("RENDER BATCHES");

            const auto sections =
                resolved.model.sections();

            for (const auto& resolvedBatch :
                resolved.resolvedRenderBatches)
            {
                const auto& batch =
                    resolved.model.renderBatches()[resolvedBatch.nativeBatchIndex];
                const auto& material = resolved.model.materials()[batch.materialIndex];

                const auto& native =
                    resolvedBatch.nativeTextureUnit();

                const auto& shader =
                    resolvedBatch.shaderSelection;

                std::cout
                    << "\nBatch "
                    << resolvedBatch.nativeBatchIndex
                    << '\n'

                    << "  Section index: "
                    << batch.sectionIndex << '\n'

                    << "  Native material index: "
                    << native.materialIndex << '\n';

                if (batch.sectionIndex < sections.size())
                {
                    const auto& section =
                        sections[batch.sectionIndex];

                    std::cout
                        << "  First index: "
                        << section.firstIndex << '\n'

                        << "  Index count: "
                        << section.indexCount << '\n'

                        << "  Triangle count: "
                        << section.triangleCount() << '\n';
                }

                std::cout
                    << "  Native flags: 0x"
                    << std::hex
                    << static_cast<unsigned>(native.flags)
                    << std::dec << '\n'

                    << "  Native flags2: 0x"
                    << std::hex
                    << native.flags2
                    << std::dec << '\n'

                    << "  Priority: "
                    << static_cast<int>(native.priority)
                    << '\n'

                    << "  Material layer: "
                    << native.materialLayer << '\n'

                    << "  Native shader ID: 0x"
                    << std::hex
                    << native.shaderId
                    << std::dec << '\n'

                    << "  Shader encoding: "
                    << (shader.isTableEncoded()
                        ? "Table"
                        : "Bit encoded")
                    << '\n'

                    << "  Vertex shader: "
                    << wow::rendering::m2::vertexShaderName(
                        shader.vertexShader)
                    << '\n'

                    << "  Pixel shader: "
                    << wow::rendering::m2::pixelShaderName(
                        shader.pixelShader)
                    << '\n'

                    << "  Recognized shaders: "
                    << yesNo(shader.isRecognized())
                    << '\n'

                    << "  Edge fade: "
                    << yesNo(
                        resolvedBatch.coordinateLayout.edgeFade)
                    << '\n'

                    << "  Shader can discard: "
                    << yesNo(
                        resolvedBatch.pixelTraits.canDiscard)
                    << '\n'

                    << "  Calculates specular: "
                    << yesNo(
                        resolvedBatch.pixelTraits
                        .calculatesSpecular())
                    << '\n';

                printMaterialState(material.state);

                std::cout
                    << "  Native texture count: "
                    << native.textureCount << '\n'

                    << "  Texture combo index: "
                    << native.textureComboIndex << '\n'

                    << "  Coordinate combo index: "
                    << native.textureCoordComboIndex << '\n'

                    << "  Weight combo index: "
                    << native.textureWeightComboIndex << '\n'

                    << "  Transform combo index: "
                    << native.textureTransformComboIndex << '\n'

                    << "  Texture bindings: "
                    << material.textureBindingCount() << '\n';

                if (!shader.isRecognized() ||
                    !material.state.hasKnownBlendMode())
                {
                    std::cout
                        << "  Warning: Texture usage "
                        << "interpretation may be incomplete.\n";
                }

                for (const auto& binding : material.textureBindings)
                {
                    printTextureBinding(binding, material);
                }

                std::cout
                    << "\n  Fully resolved: "
                    << yesNo(
                        resolvedBatch.hasResolvedRenderingMetadata())
                    << '\n';
            }

            std::cout
                << "\nRender batch summary:\n"

                << "  Total batches: "
                << resolved.model.renderBatchCount()
                << '\n'

                << "  Resolved batches: "
                << resolved.resolvedBatchCount()
                << '\n'

                << "  Unresolved batches: "
                << resolved.unresolvedBatchCount()
                << '\n'

                << "  Total texture bindings: "
                << resolved.model.textureBindingCount()
                << '\n';
        }

        void printInspectionSummary(
            const assembly::ResolvedM2Model& resolved)
        {
            printHeading("INSPECTION SUMMARY");

            std::cout
                << "Model loading: PASSED\n"
                << "Model assembly: PASSED\n"

                << "Bounding box match: "
                << yesNo(
                    resolved.boundsMatchNativeHeader())
                << '\n'

                << "All render batches resolved: "
                << yesNo(
                    resolved.areAllRenderBatchesResolved())
                << '\n';

            if (resolved.model.renderBatchCount() == 0)
            {
                std::cout
                    << "Rendering metadata: "
                    << "NO RENDER BATCHES\n";
            }
            else if (
                resolved.areAllRenderBatchesResolved())
            {
                std::cout
                    << "Rendering metadata: "
                    << "RESOLVED\n";
            }
            else
            {
                std::cout
                    << "Rendering metadata: "
                    << "PARTIALLY RESOLVED\n";
            }

            std::cout
                << "External texture files: NOT CHECKED\n"
                << "Visual rendering: NOT TESTED\n"
                << "\nInspection completed successfully.\n";
        }
    }

    int runModelInspector(
        const std::filesystem::path& m2Path,
        const std::filesystem::path& skinPath)
    {
        std::cout
            << "\nWoW Asset Inspector\n"
            << "Unified M2 Model Inspection\n"
            << "----------------------------------------\n"

            << "M2 file: "
            << m2Path.string() << '\n'

            << "SKIN file: "
            << skinPath.string() << '\n';

        const auto result =
            loaders::M2ModelLoader::load(
                m2Path,
                skinPath);

        if (!result)
        {
            const auto& error =
                result.error();

            std::cerr
                << "\nModel loading FAILED\n"

                << "Error code: "
                << static_cast<std::uint32_t>(
                    error.code)
                << '\n'

                << "Error message: "
                << error.message
                << '\n';

            if (error.offset.has_value())
            {
                std::cerr
                    << "Error offset: "
                    << *error.offset
                    << '\n';
            }

            return 1;
        }

        const auto& resolved =
            result.value();

        printModelSummary(resolved);
        printGeometryInfo(resolved);
        printSectionInfo(resolved);
        printMaterialInfo(resolved);
        printTextureInfo(resolved);
        printRenderBatchInfo(resolved);
        printInspectionSummary(resolved);

        return 0;
    }
}