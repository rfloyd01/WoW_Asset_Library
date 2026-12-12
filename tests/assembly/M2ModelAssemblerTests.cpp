#include "wow/assets/PreviewPolicy.h"
#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <utility>
#include <vector>

#include "wow/core/Result.h"
#include "wow/core/Error.h"

#include "wow/assets/ModelAsset.h"
#include "wow/assets/BlendMode.h"
#include "wow/assets/TextureSamplerState.h"
#include "wow/assets/TextureCoordinateBinding.h"

#include "wow/formats/m2/M2Header.h"
#include "wow/formats/m2/M2Vertex.h"
#include "wow/formats/m2/M2Material.h"
#include "wow/formats/m2/M2Texture.h"

#include "wow/formats/m2/skin/SkinHeader.h"
#include "wow/formats/m2/skin/SkinTopology.h"
#include "wow/formats/m2/skin/SkinSubmesh.h"
#include "wow/formats/m2/skin/SkinTextureUnit.h"

#include "wow/assembly/M2ModelAssemblyInput.h"
#include "wow/assembly/M2ModelAssembler.h"
#include "wow/assembly/ResolvedM2Model.h"
#include "wow/assembly/M2RenderBatchDraft.h"

namespace wow::assembly
{
    template<class T> concept HasCommonDraft = requires(T t) { t.batch; };
    static_assert(!HasCommonDraft<ResolvedM2RenderBatch>);
    static_assert(HasCommonDraft<M2RenderBatchDraft>);
    namespace
    {
        void appendUInt16(
            std::vector<std::byte>& data,
            std::uint16_t value)
        {
            data.push_back(
                static_cast<std::byte>(value & 0xFF));

            data.push_back(
                static_cast<std::byte>(
                    (value >> 8) & 0xFF));
        }

        core::Result<formats::m2::skin::SkinTopology>
            makeTopology(
                std::span<const std::uint16_t> lookup,
                std::span<const std::uint16_t> indices)
        {
            formats::m2::skin::SkinHeader header;

            // Reserve space for the native SKIN header.
            std::vector<std::byte> data(
                formats::m2::skin::SkinHeaderSize);

            header.vertexLookup.count =
                static_cast<std::uint32_t>(
                    lookup.size());

            header.vertexLookup.offset =
                static_cast<std::uint32_t>(
                    data.size());

            for (const auto index : lookup)
            {
                appendUInt16(data, index);
            }

            header.triangleIndices.count =
                static_cast<std::uint32_t>(
                    indices.size());

            header.triangleIndices.offset =
                static_cast<std::uint32_t>(
                    data.size());

            for (const auto index : indices)
            {
                appendUInt16(data, index);
            }

            return formats::m2::skin::SkinTopologyParser::parse(
                data,
                header);
        }

        core::Result<formats::m2::skin::SkinTopology>
            makeDefaultTopology()
        {
            constexpr std::array<std::uint16_t, 4>
                lookup
            {
                2, 0, 3, 1
            };

            constexpr std::array<std::uint16_t, 6>
                indices
            {
                1, 3, 0,
                1, 0, 2
            };

            return makeTopology(lookup, indices);
        }

        formats::m2::skin::SkinSubmesh makeSubmesh(
            std::uint16_t firstIndex,
            std::uint16_t indexCount)
        {
            formats::m2::skin::SkinSubmesh submesh;

            submesh.vertexStart = 0;
            submesh.vertexCount = 4;

            submesh.triangleStart = firstIndex;
            submesh.triangleCount = indexCount;

            return submesh;
        }

        formats::m2::skin::SkinTextureUnit makeTextureUnit(
            std::uint16_t sectionIndex,
            std::uint16_t materialIndex,
            std::uint16_t shaderId)
        {
            formats::m2::skin::SkinTextureUnit unit;

            unit.skinSectionIndex = sectionIndex;
            unit.materialIndex = materialIndex;
            unit.shaderId = shaderId;

            unit.textureCount = 1;
            unit.textureComboIndex = 0;

            return unit;
        }

        struct TestModel
        {
            formats::m2::M2Header header;

            std::vector<formats::m2::M2Vertex>
                vertices;

            std::vector<formats::m2::skin::SkinSubmesh>
                submeshes;

            std::vector<formats::m2::skin::SkinTextureUnit>
                textureUnits;

            std::vector<formats::m2::M2Material>
                materials;

            std::vector<formats::m2::M2Texture>
                textures;

            std::vector<std::uint16_t>
                textureLookup;

            std::vector<std::uint32_t>
                textureFileIds;

            TestModel()
            {
                header.magic =
                    formats::m2::M2HeaderMagic;

                header.version =
                    formats::m2::M2SupportedVersion;

                header.name = "TestModel";
                header.skinProfileCount = 1;

                // Geometry.
                vertices.resize(4);

                vertices[0].position = { 0, 0, 0 };
                vertices[1].position = { 1, 0, 0 };
                vertices[2].position = { 1, 1, 0 };
                vertices[3].position = { 0, 1, 0 };

                for (auto& vertex : vertices)
                {
                    vertex.normal = { 0, 0, 1 };
                }

                vertices[0].textureCoordinates[0] =
                { 0, 0 };

                vertices[1].textureCoordinates[0] =
                { 1, 0 };

                vertices[2].textureCoordinates[0] =
                { 1, 1 };

                vertices[3].textureCoordinates[0] =
                { 0, 1 };

                // Distinct second UV channel.
                vertices[2].textureCoordinates[1] =
                { 0.25f, 0.75f };

                header.boundingBox.min = { 0, 0, 0 };
                header.boundingBox.max = { 1, 1, 0 };

                // Mesh sections.
                submeshes =
                {
                    makeSubmesh(0, 3),
                    makeSubmesh(3, 3)
                };

                // Native materials.
                materials.resize(2);

                materials[0].flags = 0;
                materials[0].blendingMode = 0;

                materials[1].flags = 4;
                materials[1].blendingMode = 1;

                // One shared texture.
                textures.resize(1);

                textures[0].type = 0;
                textures[0].flags = 3;

                textureLookup = { 0 };
                textureFileIds = { 100 };

                // Rendering batches.
                textureUnits =
                {
                    makeTextureUnit(0, 0, 0),
                    makeTextureUnit(1, 1, 16)
                };

                synchronizeHeaderCounts();
            }

            void synchronizeHeaderCounts()
            {
                header.vertices.count =
                    static_cast<std::uint32_t>(
                        vertices.size());

                header.materials.count =
                    static_cast<std::uint32_t>(
                        materials.size());

                header.textures.count =
                    static_cast<std::uint32_t>(
                        textures.size());

                header.textureLookup.count =
                    static_cast<std::uint32_t>(
                        textureLookup.size());
            }

            core::Result<ResolvedM2Model> assemble(
                const formats::m2::skin::SkinTopology& topology) const
            {
                const formats::m2::M2NativeData model{
                    header, vertices, materials, textures, textureLookup};
                const formats::m2::skin::SkinNativeData skin{
                    {}, topology, submeshes, textureUnits};
                return M2ModelAssembler::assemble({model, skin, textureFileIds});
            }

            core::Result<ResolvedM2Model>
                assemble() const
            {
                const auto topologyResult =
                    makeDefaultTopology();

                if (!topologyResult)
                {
                    return core::Result<
                        ResolvedM2Model>::failure(
                            topologyResult.error());
                }

                return assemble(
                    topologyResult.value());
            }
        };
    }

    TEST(M2ModelAssemblerTests, AssetOnlyMatchesDiagnosticAssembly)
    {
        TestModel fixture;
        fixture.materials[1] = fixture.materials[0];
        fixture.textureUnits[1] = fixture.textureUnits[0];
        fixture.textureUnits[1].skinSectionIndex = 1;
        const auto topology = makeDefaultTopology();
        ASSERT_TRUE(topology);
        const formats::m2::M2NativeData model{fixture.header, fixture.vertices,
            fixture.materials, fixture.textures, fixture.textureLookup};
        const formats::m2::skin::SkinNativeData skin{{}, topology.value(),
            fixture.submeshes, fixture.textureUnits};
        const M2ModelAssemblyInput input{model, skin, fixture.textureFileIds};
        const auto full = M2ModelAssembler::assemble(input);
        const auto asset = M2ModelAssembler::assembleAsset(input);
        ASSERT_TRUE(full);
        ASSERT_TRUE(asset);
        const auto& a = asset.value();
        const auto& b = full.value().model;
        EXPECT_EQ(a.name(), b.name());
        EXPECT_EQ(a.boundingBox(), b.boundingBox());
        EXPECT_EQ(a.vertexCount(), b.vertexCount());
        EXPECT_EQ(a.indexCount(), b.indexCount());
        ASSERT_EQ(a.mesh().vertices().size(), b.mesh().vertices().size());
        ASSERT_EQ(a.mesh().indices().size(), b.mesh().indices().size());
        for (std::size_t i = 0; i < a.mesh().vertices().size(); ++i)
            EXPECT_EQ(a.mesh().vertices()[i], b.mesh().vertices()[i]);
        for (std::size_t i = 0; i < a.mesh().indices().size(); ++i)
            EXPECT_EQ(a.mesh().indices()[i], b.mesh().indices()[i]);
        ASSERT_EQ(a.materials().size(), b.materials().size());
        ASSERT_EQ(a.renderBatches().size(), b.renderBatches().size());
        for (std::size_t i = 0; i < a.materials().size(); ++i)
            EXPECT_EQ(a.materials()[i], b.materials()[i]);
        for (std::size_t i = 0; i < a.renderBatches().size(); ++i)
        {
            EXPECT_EQ(a.renderBatches()[i], b.renderBatches()[i]);
        }
    }

    TEST(M2ModelAssemblerTests, AssetOnlyPreservesValidationError)
    {
        TestModel fixture;
        ++fixture.header.vertices.count;
        const auto topology = makeDefaultTopology();
        ASSERT_TRUE(topology);
        const formats::m2::M2NativeData model{fixture.header, fixture.vertices,
            fixture.materials, fixture.textures, fixture.textureLookup};
        const formats::m2::skin::SkinNativeData skin{{}, topology.value(),
            fixture.submeshes, fixture.textureUnits};
        const M2ModelAssemblyInput input{model, skin, fixture.textureFileIds};
        const auto full = M2ModelAssembler::assemble(input);
        const auto asset = M2ModelAssembler::assembleAsset(input);
        ASSERT_FALSE(full);
        ASSERT_FALSE(asset);
        EXPECT_EQ(asset.error().code, full.error().code);
        EXPECT_EQ(asset.error().message, full.error().message);
        EXPECT_EQ(asset.error().offset, full.error().offset);
    }

    TEST(M2ModelAssemblerTests, SharesResolvedIdenticalMaterialsInFirstOccurrenceOrder)
    {
        TestModel fixture;
        fixture.materials[1] = fixture.materials[0];
        fixture.textureUnits[1] = fixture.textureUnits[0];
        fixture.textureUnits[1].skinSectionIndex = 1;
        fixture.textureUnits[1].materialIndex = 1;
        auto distinct = fixture.textureUnits[0];
        distinct.materialLayer = 1;
        fixture.textureUnits.insert(fixture.textureUnits.begin() + 1, distinct);
        const auto result = fixture.assemble();
        ASSERT_TRUE(result);
        const auto& resolved = result.value();
        ASSERT_TRUE(resolved.areAllRenderBatchesResolved());
        ASSERT_EQ(resolved.model.materials().size(), 2u);
        const auto batches = resolved.model.renderBatches();
        ASSERT_EQ(batches.size(), 3u);
        EXPECT_EQ(batches[0].materialIndex, 0u);
        EXPECT_EQ(batches[1].materialIndex, 1u);
        EXPECT_EQ(batches[2].materialIndex, 0u);
        EXPECT_EQ(batches[2].sectionIndex, 1u);
        EXPECT_EQ(resolved.resolvedRenderBatches[2].nativeMaterialIndex(), 1u);
        EXPECT_EQ(resolved.model.textureBindingCount(), 3u);
    }

    TEST(M2ModelAssemblerTests, DoesNotShareUnresolvedIdenticalMaterials)
    {
        TestModel fixture;
        fixture.materials[0].flags = 0x8000;
        fixture.textureUnits[1] = fixture.textureUnits[0];
        const auto result = fixture.assemble();
        ASSERT_TRUE(result);
        EXPECT_FALSE(result.value().areAllRenderBatchesResolved());
        EXPECT_EQ(result.value().model.materials().size(), 2u);
    }

    TEST(M2ModelAssemblerTests, DoesNotShareDifferentNativeAnimationReferences)
    {
        TestModel fixture;
        fixture.textureUnits[1] = fixture.textureUnits[0];
        fixture.textureUnits[1].textureWeightComboIndex = 1;
        const auto result = fixture.assemble();
        ASSERT_TRUE(result);
        EXPECT_EQ(result.value().model.materials().size(), 2u);
    }

    TEST(M2ModelAssemblerTests, AssemblesValidModel)
    {
        const TestModel fixture;

        const auto result = fixture.assemble();

        ASSERT_TRUE(result);

        EXPECT_FALSE(result.value().model.empty());
        EXPECT_TRUE(
            result.value().areAllRenderBatchesResolved());
    }

    TEST(M2ModelAssemblerTests, PreservesModelName)
    {
        const TestModel fixture;

        const auto result = fixture.assemble();

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value().model.name(),
            "TestModel");
    }

    TEST(M2ModelAssemblerTests, PreservesGeometryCounts)
    {
        const TestModel fixture;

        const auto result = fixture.assemble();

        ASSERT_TRUE(result);

        const auto& model = result.value().model;

        EXPECT_EQ(model.vertexCount(), 4u);
        EXPECT_EQ(model.indexCount(), 6u);
        EXPECT_EQ(model.triangleCount(), 2u);
    }

    TEST(M2ModelAssemblerTests, ResolvesNonIdentityVertexLookup)
    {
        const TestModel fixture;

        const auto result = fixture.assemble();

        ASSERT_TRUE(result);

        const auto indices =
            result.value().model.mesh().indices();

        constexpr std::array<std::uint32_t, 6>
            expected
        {
            0, 1, 2,
            0, 2, 3
        };

        ASSERT_EQ(indices.size(), expected.size());

        for (std::size_t i = 0; i < expected.size(); ++i)
        {
            EXPECT_EQ(indices[i], expected[i]);
        }
    }

    TEST(M2ModelAssemblerTests, PreservesVertexAttributes)
    {
        const TestModel fixture;

        const auto result = fixture.assemble();

        ASSERT_TRUE(result);

        const auto vertices =
            result.value().model.mesh().vertices();

        ASSERT_EQ(
            vertices.size(),
            fixture.vertices.size());

        for (std::size_t i = 0; i < vertices.size(); ++i)
        {
            SCOPED_TRACE(i);

            EXPECT_EQ(
                vertices[i].position,
                fixture.vertices[i].position);

            EXPECT_EQ(
                vertices[i].normal,
                fixture.vertices[i].normal);

            EXPECT_EQ(
                vertices[i].textureCoordinates,
                fixture.vertices[i].textureCoordinates);
        }
    }

    TEST(M2ModelAssemblerTests, PreservesMeshSections)
    {
        const TestModel fixture;

        const auto result = fixture.assemble();

        ASSERT_TRUE(result);

        const auto sections =
            result.value().model.sections();

        ASSERT_EQ(sections.size(), 2u);

        EXPECT_EQ(sections[0].firstIndex, 0u);
        EXPECT_EQ(sections[0].indexCount, 3u);

        EXPECT_EQ(sections[1].firstIndex, 3u);
        EXPECT_EQ(sections[1].indexCount, 3u);
    }

    TEST(M2ModelAssemblerTests, PreservesRenderBatchReferences)
    {
        const TestModel fixture;

        const auto result = fixture.assemble();

        ASSERT_TRUE(result);

        const auto batches =
            result.value().model.renderBatches();

        ASSERT_EQ(batches.size(), 2u);

        EXPECT_EQ(batches[0].sectionIndex, 0u);
        EXPECT_EQ(batches[1].sectionIndex, 1u);
    }

    TEST(M2ModelAssemblerTests, MatchesNativeBoundingBox)
    {
        const TestModel fixture;

        const auto result = fixture.assemble();

        ASSERT_TRUE(result);

        EXPECT_TRUE(
            result.value().boundsMatchNativeHeader());
    }

    TEST(M2ModelAssemblerTests, AllowsNativeBoundingBoxMismatch)
    {
        TestModel fixture;

        fixture.header.boundingBox.max =
        { 10, 10, 10 };

        const auto result = fixture.assemble();

        ASSERT_TRUE(result);

        EXPECT_FALSE(
            result.value().boundsMatchNativeHeader());

        const math::Vector3 expectedMax
        {
            1, 1, 0
        };

        EXPECT_EQ(
            result.value().model.boundingBox().max,
            expectedMax);
    }

    TEST(M2ModelAssemblerTests, ResolvesMaterialStates)
    {
        const TestModel fixture;

        const auto result = fixture.assemble();

        ASSERT_TRUE(result);

        const auto batches =
            result.value().model.renderBatches();

        ASSERT_EQ(batches.size(), 2u);

        EXPECT_EQ(
            result.value().model.materials()[batches[0].materialIndex].state.blendMode,
            assets::BlendMode::Opaque);

        EXPECT_FALSE(result.value().model.materials()[batches[0].materialIndex].state.twoSided);

        EXPECT_EQ(
            result.value().model.materials()[batches[1].materialIndex].state.blendMode,
            assets::BlendMode::Masked);

        EXPECT_TRUE(result.value().model.materials()[batches[1].materialIndex].state.twoSided);
    }

    TEST(M2ModelAssemblerTests, ResolvesSharedTexture)
    {
        const TestModel fixture;

        const auto result = fixture.assemble();

        ASSERT_TRUE(result);

        const auto& resolved = result.value();

        EXPECT_EQ(resolved.textureCount(), 1u);

        EXPECT_EQ(
            resolved.model.textureBindingCount(),
            2u);

        const auto batches =
            resolved.model.renderBatches();

        ASSERT_EQ(batches.size(), 2u);
        ASSERT_EQ(result.value().model.materials()[batches[0].materialIndex].textureBindingCount(), 1u);
        ASSERT_EQ(result.value().model.materials()[batches[1].materialIndex].textureBindingCount(), 1u);

        const auto& first =
            result.value().model.materials()[batches[0].materialIndex].textureBindings[0];

        const auto& second =
            result.value().model.materials()[batches[1].materialIndex].textureBindings[0];

        EXPECT_EQ(first.reference.fileDataId, 100u);
        EXPECT_EQ(first.reference, second.reference);
    }

    TEST(M2ModelAssemblerTests, PreservesTextureSamplerState)
    {
        const TestModel fixture;

        const auto result = fixture.assemble();

        ASSERT_TRUE(result);

        for (const auto& batch :
            result.value().model.renderBatches())
        {
            ASSERT_EQ(result.value().model.materials()[batch.materialIndex].textureBindingCount(), 1u);

            const auto& sampler =
                result.value().model.materials()[batch.materialIndex].textureBindings[0].sampler;

            EXPECT_EQ(
                sampler.addressU,
                assets::TextureAddressMode::Repeat);

            EXPECT_EQ(
                sampler.addressV,
                assets::TextureAddressMode::Repeat);
        }
    }

    TEST(M2ModelAssemblerTests, ResolvesShaderSelections)
    {
        const TestModel fixture;

        const auto result = fixture.assemble();

        ASSERT_TRUE(result);

        const auto& batches =
            result.value().resolvedRenderBatches;

        ASSERT_EQ(batches.size(), 2u);

        EXPECT_EQ(
            batches[0].shaderSelection.vertexShader,
            wow::rendering::m2::M2VertexShader::Diffuse_T1);

        EXPECT_EQ(
            batches[0].shaderSelection.pixelShader,
            wow::rendering::m2::M2PixelShader::Combiners_Opaque);

        EXPECT_EQ(
            batches[1].shaderSelection.vertexShader,
            wow::rendering::m2::M2VertexShader::Diffuse_T1);

        EXPECT_EQ(
            batches[1].shaderSelection.pixelShader,
            wow::rendering::m2::M2PixelShader::Combiners_Mod);
    }

    TEST(M2ModelAssemblerTests, ResolvesVertexCoordinates)
    {
        const TestModel fixture;

        const auto result = fixture.assemble();

        ASSERT_TRUE(result);

        for (const auto& batch :
            result.value().resolvedRenderBatches)
        {
            EXPECT_EQ(
                batch.coordinateLayout.coordinates[0].source,
                assets::TextureCoordinateSource::UV0);
        }
    }

    TEST(M2ModelAssemblerTests, ResolvesEffectiveTextureUsage)
    {
        const TestModel fixture;

        const auto result = fixture.assemble();

        ASSERT_TRUE(result);

        const auto batches =
            result.value().model.renderBatches();

        ASSERT_EQ(batches.size(), 2u);
        ASSERT_EQ(result.value().model.materials()[batches[0].materialIndex].textureBindingCount(), 1u);
        ASSERT_EQ(result.value().model.materials()[batches[1].materialIndex].textureBindingCount(), 1u);

        const auto& opaque =
            result.value().model.materials()[batches[0].materialIndex].textureBindings[0];

        const auto& masked =
            result.value().model.materials()[batches[1].materialIndex].textureBindings[0];

        EXPECT_TRUE(assets::PreviewPolicy::effectiveUsage(result.value().model.materials()[batches[0].materialIndex], opaque).rgb);
        EXPECT_FALSE(assets::PreviewPolicy::effectiveUsage(result.value().model.materials()[batches[0].materialIndex], opaque).alpha);

        EXPECT_TRUE(assets::PreviewPolicy::effectiveUsage(result.value().model.materials()[batches[1].materialIndex], masked).rgb);
        EXPECT_TRUE(assets::PreviewPolicy::effectiveUsage(result.value().model.materials()[batches[1].materialIndex], masked).alpha);
    }

    TEST(M2ModelAssemblerTests, KeepsGenericAndResolvedBatchesConsistent)
    {
        const TestModel fixture;

        const auto result = fixture.assemble();

        ASSERT_TRUE(result);

        const auto& resolved = result.value();

        const auto batches =
            resolved.model.renderBatches();

        ASSERT_EQ(
            batches.size(),
            resolved.resolvedRenderBatches.size());

        for (std::size_t i = 0; i < batches.size(); ++i)
        {
            EXPECT_EQ(
                batches[i].sectionIndex,
                resolved.resolvedRenderBatches[i].nativeTextureUnit().skinSectionIndex);
            EXPECT_EQ(resolved.model.materials()[batches[i].materialIndex].state,
                resolved.resolvedRenderBatches[i].resolvedMaterial.state);
        }
    }

    template<class T>
    concept OwnsCommonBinding = requires(T value) { value.binding; };
    static_assert(!OwnsCommonBinding<rendering::m2::M2NativeBindingDiagnostic>);
    static_assert(OwnsCommonBinding<rendering::m2::ResolvedM2TextureBinding>);

    TEST(M2ModelAssemblerTests, RetainsBindingProvenanceWithoutCommonBindingCopies)
    {
        const TestModel fixture;
        const auto result = fixture.assemble();
        ASSERT_TRUE(result);
        const auto& resolved = result.value();
        const auto common = resolved.model.renderBatches();
        ASSERT_EQ(common.size(), resolved.resolvedRenderBatches.size());
        for (std::size_t i = 0; i < common.size(); ++i)
        {
            const auto& native = resolved.resolvedRenderBatches[i];
            const auto& bindings = resolved.model.materials()[common[i].materialIndex].textureBindings;
            ASSERT_EQ(native.textureResolution.bindingCount(), bindings.size());
            EXPECT_EQ(native.hasResolvedRenderingMetadata(), common[i].renderingMetadataResolved);
            for (std::size_t slot = 0; slot < bindings.size(); ++slot)
            {
                const auto& provenance = native.textureResolution.bindings[slot];
                ASSERT_LT(provenance.textureLookupIndex, resolved.nativeTextureLookup.size());
                ASSERT_LT(provenance.textureIndex, resolved.resolvedTextures.size());
                EXPECT_EQ(resolved.nativeTextureLookup[provenance.textureLookupIndex], provenance.textureIndex);
                EXPECT_EQ(resolved.resolvedTextures[provenance.textureIndex].reference, bindings[slot].reference);
                EXPECT_TRUE(provenance.isFullyResolved());
            }
        }
    }

    TEST(M2ModelAssemblerTests, ReportsResolvedBatchCounts)
    {
        const TestModel fixture;

        const auto result = fixture.assemble();

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value().resolvedBatchCount(),
            2u);

        EXPECT_EQ(
            result.value().unresolvedBatchCount(),
            0u);

        EXPECT_TRUE(
            result.value().areAllRenderBatchesResolved());
    }

    TEST(M2ModelAssemblerTests, PreservesNativeHeader)
    {
        TestModel fixture;

        fixture.header.globalFlags = 0x80;

        const auto result = fixture.assemble();

        ASSERT_TRUE(result);

        const auto& header =
            result.value().nativeHeader;

        EXPECT_EQ(header.name, fixture.header.name);
        EXPECT_EQ(header.magic, fixture.header.magic);
        EXPECT_EQ(header.version, fixture.header.version);
        EXPECT_EQ(header.globalFlags, 0x80u);

        EXPECT_EQ(
            header.vertices,
            fixture.header.vertices);

        EXPECT_EQ(
            header.boundingBox,
            fixture.header.boundingBox);
    }

    TEST(M2ModelAssemblerTests, PreservesNativeSubmeshes)
    {
        const TestModel fixture;

        const auto result = fixture.assemble();

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value().nativeSubmeshes,
            fixture.submeshes);
    }

    TEST(M2ModelAssemblerTests, PreservesNativeMaterials)
    {
        const TestModel fixture;

        const auto result = fixture.assemble();

        ASSERT_TRUE(result);

        const auto& resolved = result.value();

        ASSERT_EQ(
            resolved.materialCount(),
            fixture.materials.size());

        for (std::size_t i = 0;
            i < fixture.materials.size();
            ++i)
        {
            EXPECT_EQ(
                resolved.resolvedMaterials[i].nativeMaterial,
                fixture.materials[i]);
        }
    }

    TEST(M2ModelAssemblerTests, PreservesNativeTextures)
    {
        const TestModel fixture;

        const auto result = fixture.assemble();

        ASSERT_TRUE(result);

        const auto& resolved = result.value();

        ASSERT_EQ(resolved.textureCount(), 1u);

        EXPECT_EQ(
            resolved.resolvedTextures[0].nativeTexture,
            fixture.textures[0]);

        EXPECT_EQ(
            resolved.resolvedTextures[0].nativeFileDataId,
            100u);
    }

    TEST(M2ModelAssemblerTests, PreservesNativeTextureLookup)
    {
        const TestModel fixture;

        const auto result = fixture.assemble();

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value().nativeTextureLookup,
            fixture.textureLookup);
    }

    TEST(M2ModelAssemblerTests, PreservesNativeTextureFileIds)
    {
        const TestModel fixture;

        const auto result = fixture.assemble();

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value().nativeTextureFileIds,
            fixture.textureFileIds);
    }

    TEST(M2ModelAssemblerTests, PreservesNativeTextureUnits)
    {
        TestModel fixture;

        fixture.textureUnits[1].priority = -2;
        fixture.textureUnits[1].materialLayer = 3;

        const auto result = fixture.assemble();

        ASSERT_TRUE(result);

        const auto& batches =
            result.value().resolvedRenderBatches;

        ASSERT_EQ(
            batches.size(),
            fixture.textureUnits.size());

        for (std::size_t i = 0; i < batches.size(); ++i)
        {
            EXPECT_EQ(
                batches[i].nativeTextureUnit(),
                fixture.textureUnits[i]);

            EXPECT_EQ(
                batches[i].nativeBatchIndex,
                i);
        }
    }

    TEST(M2ModelAssemblerTests, OwnsDataAfterInputsAreDestroyed)
    {
        const auto result = []
            {
                const TestModel fixture;

                return fixture.assemble();
            }();

        ASSERT_TRUE(result);

        const auto& resolved = result.value();

        EXPECT_EQ(resolved.model.name(), "TestModel");
        EXPECT_EQ(resolved.model.vertexCount(), 4u);
        EXPECT_EQ(resolved.model.sectionCount(), 2u);
        EXPECT_EQ(resolved.model.renderBatchCount(), 2u);

        EXPECT_EQ(resolved.materialCount(), 2u);
        EXPECT_EQ(resolved.textureCount(), 1u);

        ASSERT_EQ(
            resolved.nativeTextureFileIds.size(),
            1u);

        EXPECT_EQ(
            resolved.nativeTextureFileIds[0],
            100u);

        EXPECT_TRUE(
            resolved.areAllRenderBatchesResolved());
    }

    TEST(M2ModelAssemblerTests, RejectsVertexCountMismatch)
    {
        TestModel fixture;

        ++fixture.header.vertices.count;

        const auto result = fixture.assemble();

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidData);

        EXPECT_NE(
            result.error().message.find(
                "vertex count mismatch"),
            std::string::npos);
    }

    TEST(M2ModelAssemblerTests, RejectsMaterialCountMismatch)
    {
        TestModel fixture;

        ++fixture.header.materials.count;

        const auto result = fixture.assemble();

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidData);

        EXPECT_NE(
            result.error().message.find(
                "material count mismatch"),
            std::string::npos);
    }

    TEST(M2ModelAssemblerTests, RejectsTextureCountMismatch)
    {
        TestModel fixture;

        ++fixture.header.textures.count;

        const auto result = fixture.assemble();

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidData);

        EXPECT_NE(
            result.error().message.find(
                "texture count mismatch"),
            std::string::npos);
    }

    TEST(M2ModelAssemblerTests, RejectsTextureLookupCountMismatch)
    {
        TestModel fixture;

        ++fixture.header.textureLookup.count;

        const auto result = fixture.assemble();

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidData);

        EXPECT_NE(
            result.error().message.find(
                "texture lookup count mismatch"),
            std::string::npos);
    }

    TEST(M2ModelAssemblerTests, PropagatesMeshAssemblyFailure)
    {
        TestModel fixture;

        fixture.vertices.resize(3);
        fixture.synchronizeHeaderCounts();

        const auto result = fixture.assemble();

        ASSERT_FALSE(result);

        EXPECT_NE(
            result.error().message.find(
                "M2 mesh assembly"),
            std::string::npos);
    }

    TEST(M2ModelAssemblerTests, PropagatesMisalignedSectionFailure)
    {
        TestModel fixture;

        fixture.submeshes[0].triangleStart = 1;

        const auto result = fixture.assemble();

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::InvalidData);

        EXPECT_NE(
            result.error().message.find(
                "M2 section assembly"),
            std::string::npos);
    }

    TEST(M2ModelAssemblerTests, PropagatesSectionBoundsFailure)
    {
        TestModel fixture;

        fixture.submeshes[1].triangleCount = 6;

        const auto result = fixture.assemble();

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::OutOfBounds);
    }

    TEST(M2ModelAssemblerTests, PropagatesUnsupportedSectionLevel)
    {
        TestModel fixture;

        fixture.submeshes[0].level = 1;

        const auto result = fixture.assemble();

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::UnsupportedFormat);
    }

    TEST(M2ModelAssemblerTests, PropagatesTextureFileIdMismatch)
    {
        TestModel fixture;

        fixture.textureFileIds.push_back(200);

        const auto result = fixture.assemble();

        ASSERT_FALSE(result);

        EXPECT_NE(
            result.error().message.find(
                "M2 texture resolution"),
            std::string::npos);
    }

    TEST(M2ModelAssemblerTests, PropagatesInvalidBatchSection)
    {
        TestModel fixture;

        fixture.textureUnits[1].skinSectionIndex = 2;

        const auto result = fixture.assemble();

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::OutOfBounds);

        EXPECT_NE(
            result.error().message.find(
                "M2 render batch resolution"),
            std::string::npos);
    }

    TEST(M2ModelAssemblerTests, PropagatesInvalidBatchMaterial)
    {
        TestModel fixture;

        fixture.textureUnits[1].materialIndex = 2;

        const auto result = fixture.assemble();

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::OutOfBounds);
    }

    TEST(M2ModelAssemblerTests, PropagatesInvalidTextureCombo)
    {
        TestModel fixture;

        fixture.textureUnits[1].textureComboIndex = 1;

        const auto result = fixture.assemble();

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::OutOfBounds);
    }

    TEST(M2ModelAssemblerTests, PropagatesInvalidTextureLookupEntry)
    {
        TestModel fixture;

        fixture.textureLookup[0] = 1;

        const auto result = fixture.assemble();

        ASSERT_FALSE(result);

        EXPECT_EQ(
            result.error().code,
            core::ErrorCode::OutOfBounds);
    }

    TEST(M2ModelAssemblerTests, PreservesNestedErrorContext)
    {
        TestModel fixture;

        fixture.textureUnits[1].textureComboIndex = 99;

        const auto result = fixture.assemble();

        ASSERT_FALSE(result);

        EXPECT_NE(
            result.error().message.find(
                "M2 render batch resolution"),
            std::string::npos);

        EXPECT_NE(
            result.error().message.find("batch 1"),
            std::string::npos);
    }

    TEST(M2ModelAssemblerTests, AllowsUnknownShader)
    {
        TestModel fixture;

        fixture.textureUnits[1].shaderId = 0x8024;

        const auto result = fixture.assemble();

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value().resolvedBatchCount(),
            1u);

        EXPECT_EQ(
            result.value().unresolvedBatchCount(),
            1u);

        EXPECT_FALSE(
            result.value().areAllRenderBatchesResolved());
    }

    TEST(M2ModelAssemblerTests, AllowsUnknownMaterialFlags)
    {
        TestModel fixture;

        fixture.materials[1].flags |= 0x8000;

        const auto result = fixture.assemble();

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value().unresolvedBatchCount(),
            1u);

        EXPECT_TRUE(
            result.value().resolvedMaterials[1]
            .hasUnknownFlags());
    }

    TEST(M2ModelAssemblerTests, AllowsUnknownBlendMode)
    {
        TestModel fixture;

        fixture.materials[1].blendingMode = 255;

        const auto result = fixture.assemble();

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value().unresolvedBatchCount(),
            1u);

        EXPECT_EQ(
            result.value().model.materials()[result.value().model.renderBatches()[1].materialIndex]
            .state.blendMode,
            assets::BlendMode::Unknown);
    }

    TEST(M2ModelAssemblerTests, AllowsUnresolvedSharedTexture)
    {
        TestModel fixture;

        fixture.textures[0].type = 1;
        fixture.textureFileIds.clear();

        const auto result = fixture.assemble();

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value().resolvedBatchCount(),
            0u);

        EXPECT_EQ(
            result.value().unresolvedBatchCount(),
            2u);

        EXPECT_FALSE(
            result.value().areAllRenderBatchesResolved());
    }

    TEST(M2ModelAssemblerTests, AllowsFilenameBasedTexture)
    {
        TestModel fixture;

        fixture.textureFileIds.clear();

        fixture.textures[0].filename =
            "world/test/texture.blp";

        const auto result = fixture.assemble();

        ASSERT_TRUE(result);

        EXPECT_TRUE(
            result.value().areAllRenderBatchesResolved());

        const auto& texture =
            result.value().resolvedTextures[0];

        EXPECT_EQ(
            texture.reference.filename,
            "world/test/texture.blp");

        EXPECT_FALSE(
            texture.reference.hasFileDataId());

        EXPECT_TRUE(
            texture.reference.hasFilename());
    }

    TEST(M2ModelAssemblerTests, IgnoresUnusedUnresolvedMaterialInBatchSummary)
    {
        TestModel fixture;

        formats::m2::M2Material unusedMaterial;

        unusedMaterial.blendingMode = 255;

        fixture.materials.push_back(unusedMaterial);
        fixture.synchronizeHeaderCounts();

        const auto result = fixture.assemble();

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value().materialCount(),
            3u);

        EXPECT_FALSE(
            result.value().resolvedMaterials[2]
            .isFullyResolved());

        EXPECT_TRUE(
            result.value().areAllRenderBatchesResolved());
    }

    TEST(M2ModelAssemblerTests, AllowsMultipleBatchesPerSection)
    {
        TestModel fixture;

        fixture.textureUnits[1].skinSectionIndex = 0;

        const auto result = fixture.assemble();

        ASSERT_TRUE(result);

        const auto& model = result.value().model;

        EXPECT_EQ(model.sectionCount(), 2u);
        EXPECT_EQ(model.renderBatchCount(), 2u);
        EXPECT_EQ(model.triangleCount(), 2u);

        const auto batches = model.renderBatches();

        EXPECT_EQ(batches[0].sectionIndex, 0u);
        EXPECT_EQ(batches[1].sectionIndex, 0u);

        EXPECT_NE(
            result.value().model.materials()[batches[0].materialIndex],
            result.value().model.materials()[batches[1].materialIndex]);
    }

    TEST(M2ModelAssemblerTests, PreservesNativeBatchOrder)
    {
        TestModel fixture;

        std::swap(
            fixture.textureUnits[0],
            fixture.textureUnits[1]);

        const auto result = fixture.assemble();

        ASSERT_TRUE(result);

        const auto& batches =
            result.value().resolvedRenderBatches;

        ASSERT_EQ(batches.size(), 2u);

        EXPECT_EQ(batches[0].nativeTextureUnit().skinSectionIndex, 1u);
        EXPECT_EQ(batches[1].nativeTextureUnit().skinSectionIndex, 0u);

        EXPECT_EQ(batches[0].nativeBatchIndex, 0u);
        EXPECT_EQ(batches[1].nativeBatchIndex, 1u);
    }

    TEST(M2ModelAssemblerTests, AllowsSectionsWithoutRenderBatches)
    {
        TestModel fixture;

        fixture.textureUnits.clear();

        const auto result = fixture.assemble();

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value().model.sectionCount(),
            2u);

        EXPECT_EQ(
            result.value().model.renderBatchCount(),
            0u);

        EXPECT_TRUE(
            result.value().areAllRenderBatchesResolved());
    }

    TEST(M2ModelAssemblerTests, AllowsGeometryWithoutSections)
    {
        TestModel fixture;

        fixture.submeshes.clear();
        fixture.textureUnits.clear();

        const auto result = fixture.assemble();

        ASSERT_TRUE(result);

        EXPECT_EQ(
            result.value().model.triangleCount(),
            2u);

        EXPECT_EQ(
            result.value().model.sectionCount(),
            0u);
    }

    TEST(M2ModelAssemblerTests, AllowsEmptyModel)
    {
        TestModel fixture;

        fixture.vertices.clear();
        fixture.submeshes.clear();
        fixture.textureUnits.clear();
        fixture.materials.clear();
        fixture.textures.clear();
        fixture.textureLookup.clear();
        fixture.textureFileIds.clear();

        fixture.header.boundingBox = {};

        fixture.synchronizeHeaderCounts();

        const auto topologyResult =
            makeTopology({}, {});

        ASSERT_TRUE(topologyResult);

        const auto result =
            fixture.assemble(topologyResult.value());

        ASSERT_TRUE(result);

        const auto& resolved = result.value();

        EXPECT_TRUE(resolved.model.empty());

        EXPECT_EQ(resolved.model.vertexCount(), 0u);
        EXPECT_EQ(resolved.model.triangleCount(), 0u);
        EXPECT_EQ(resolved.model.sectionCount(), 0u);
        EXPECT_EQ(resolved.model.renderBatchCount(), 0u);

        EXPECT_EQ(resolved.materialCount(), 0u);
        EXPECT_EQ(resolved.textureCount(), 0u);

        EXPECT_TRUE(
            resolved.areAllRenderBatchesResolved());

        EXPECT_TRUE(
            resolved.boundsMatchNativeHeader());
    }
}
