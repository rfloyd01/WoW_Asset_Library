#include "SnapshotCapture.h"
#include "Checksum.h"
#include <gtest/gtest.h>
#include <stdexcept>
using namespace wow;
using namespace wow::regression;

TEST(SnapshotCaptureTests, GeometryCapturesOrderedAttributes) {
    std::vector<assets::MeshVertex> vertices(3);
    vertices[1].position.x=1; vertices[2].position.y=2;
    vertices[0].textureCoordinates[1].x=0.5f;
    auto mesh=assets::StaticMesh::create(vertices,{0,1,2},{{0,3}});
    ASSERT_TRUE(mesh.hasValue());
    auto model=assets::ModelAsset::createFromDrafts("triangle",std::move(mesh).value(),{});
    ASSERT_TRUE(model.hasValue());
    auto s=SnapshotCapture::geometry(model.value());
    EXPECT_EQ(s.vertexCount,3u); EXPECT_EQ(s.indexCount,3u); EXPECT_EQ(s.triangleCount,1u);
    EXPECT_EQ(s.boundsMax,(std::array<float,3>{1,2,0}));
    ASSERT_EQ(s.sections.size(),1u); EXPECT_EQ(s.sections[0].indexCount,3u);
    Checksum c; for(auto i:{0u,1u,2u}) c.appendUInt32(i);
    EXPECT_EQ(s.indicesChecksum,c.hex()); EXPECT_NE(s.uv0Checksum,s.uv1Checksum);
    EXPECT_EQ(s,SnapshotCapture::geometry(model.value()));
}
TEST(SnapshotCaptureTests, BatchCapturesEffectiveMaterialAndBinding) {
    assembly::ResolvedM2RenderBatch b;
    assets::RenderBatch batch{};
    assets::Material material{};
    b.nativeBatchIndex=7; batch.sectionIndex=2;
    material.state.blendMode=assets::BlendMode::Masked;
    material.state.twoSided=true; material.state.depthWrite=false;
    assets::TextureBinding t; t.slot=1; t.reference.fileDataId=42;
    t.coordinates.source=assets::TextureCoordinateSource::UV1;
    t.sampler.addressU=assets::TextureAddressMode::Repeat;
    t.diffuseUsage={true,false}; material.textureBindings.push_back(t);
    b.pixelTraits.diffuse.textureRgbMask=2;
    auto s=SnapshotCapture::renderBatch(b, batch, material);
    EXPECT_EQ(s.nativeBatchIndex,7u); EXPECT_EQ(s.sectionIndex,2u);
    EXPECT_EQ(s.material.blendMode,"Masked"); EXPECT_TRUE(s.material.twoSided);
    EXPECT_FALSE(s.material.depthWrite); EXPECT_EQ(s.shader.diffuse.textureRgbMask,2u);
    ASSERT_EQ(s.textureBindings.size(),1u);
    EXPECT_EQ(s.textureBindings[0].fileDataId,42u);
    EXPECT_EQ(s.textureBindings[0].coordinates.source,"UV1");
    EXPECT_EQ(s.textureBindings[0].addressU,"Repeat");
    EXPECT_TRUE(s.textureBindings[0].diffuseUsage.rgb);
}
TEST(SnapshotCaptureTests, UnknownEnumValueFailsExplicitly) {
    assembly::ResolvedM2RenderBatch b;
    assets::RenderBatch batch{};
    assets::Material material{};
    material.state.blendMode=static_cast<assets::BlendMode>(255);
    EXPECT_THROW(SnapshotCapture::renderBatch(b, batch, material),std::runtime_error);
}
