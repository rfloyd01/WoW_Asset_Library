#include "wow/assets/PreviewPolicy.h"
#include "SnapshotCapture.h"
#include "Checksum.h"
#include "wow/rendering/m2/M2ShaderNames.h"
#include "wow/sources/wowexport/WowExportModelLoader.h"
#include "wow/exporters/ObjModelExporter.h"
#include "wow/loaders/AssetLoadingContext.h"
#include "wow/formats/blp/BlpParser.h"
#include "wow/formats/blp/BlpDecoder.h"
#include "wow/io/BinaryFile.h"
#include <algorithm>
#include <map>
#include <stdexcept>
#include <tuple>
#include <utility>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <span>
#include <string>

namespace wow::regression {
namespace {
namespace fs = std::filesystem;
template<class T> T require(core::Result<T> result, const std::string& context) {
    if (!result) throw std::runtime_error(context + ": " + result.error().message);
    return std::move(result).value();
}
std::string makeRelativePath(const fs::path& root, const fs::path& file) {
    auto p = fs::canonical(file).lexically_relative(fs::canonical(root));
    if (p.empty() || p == "." || p.is_absolute() || *p.begin() == "..")
        throw std::runtime_error("File outside capture root: " + file.string());
    return p.generic_string();
}
std::string hash(std::span<const std::byte> bytes) {
    Checksum c; c.appendBytes(bytes); return c.hex();
}
std::optional<std::uint32_t> idOrNull(std::uint32_t id) {
    return id ? std::optional<std::uint32_t>{id} : std::nullopt;
}
std::string name(assets::BlendMode value) {
    switch (value) {
    case assets::BlendMode::Unknown: return "Unknown";
    case assets::BlendMode::Opaque: return "Opaque";
    case assets::BlendMode::Masked: return "Masked";
    case assets::BlendMode::AlphaBlend: return "AlphaBlend";
    case assets::BlendMode::Additive: return "Additive";
    case assets::BlendMode::AlphaAdditive: return "AlphaAdditive";
    case assets::BlendMode::Modulate: return "Modulate";
    case assets::BlendMode::Modulate2x: return "Modulate2x";
    case assets::BlendMode::BlendAdd: return "BlendAdd";
    }
    throw std::runtime_error("Unmapped enum value");
}
std::string name(assets::TextureCoordinateSource value) {
    switch (value) {
    case assets::TextureCoordinateSource::Unknown: return "Unknown";
    case assets::TextureCoordinateSource::ConstantZero: return "ConstantZero";
    case assets::TextureCoordinateSource::UV0: return "UV0";
    case assets::TextureCoordinateSource::UV1: return "UV1";
    case assets::TextureCoordinateSource::Environment: return "Environment";
    }
    throw std::runtime_error("Unmapped enum value");
}
std::string name(assets::TextureTransformSlot value) {
    switch (value) {
    case assets::TextureTransformSlot::None: return "None";
    case assets::TextureTransformSlot::First: return "First";
    case assets::TextureTransformSlot::Second: return "Second";
    }
    throw std::runtime_error("Unmapped enum value");
}
std::string name(assets::TextureAddressMode value) {
    switch (value) {
    case assets::TextureAddressMode::Clamp: return "Clamp";
    case assets::TextureAddressMode::Repeat: return "Repeat";
    }
    throw std::runtime_error("Unmapped enum value");
}
std::string name(formats::blp::BlpContentType value) {
    switch (value) {
    case formats::blp::BlpContentType::Jpeg: return "Jpeg";
    case formats::blp::BlpContentType::Direct: return "Direct";
    }
    throw std::runtime_error("Unmapped enum value");
}
std::string name(formats::blp::BlpEncoding value) {
    switch (value) {
    case formats::blp::BlpEncoding::Palettized: return "Palettized";
    case formats::blp::BlpEncoding::Dxt: return "Dxt";
    case formats::blp::BlpEncoding::Bgra: return "Bgra";
    }
    throw std::runtime_error("Unmapped enum value");
}
TextureCoordinateSnapshot coordinates(const assets::TextureCoordinateBinding& c) {
    return {name(c.source), name(c.transformSlot)};
}
TextureChannelUsageSnapshot usage(const assets::TextureChannelUsage& u) {
    return {u.rgb, u.alpha};
}
ShaderDependenciesSnapshot dependencies(const wow::rendering::m2::M2ShaderDependencies& d) {
    return {d.textureRgbMask, d.textureAlphaMask, d.textureWeightMask};
}
}
GeometrySnapshot SnapshotCapture::geometry(const assets::ModelAsset& model) {
    GeometrySnapshot s;
    s.vertexCount=model.vertexCount(); s.indexCount=model.indexCount();
    s.triangleCount=model.triangleCount();
    const auto& b=model.boundingBox();
    s.boundsMin={b.min.x,b.min.y,b.min.z}; s.boundsMax={b.max.x,b.max.y,b.max.z};
    Checksum p,n,u0,u1,i;
    for (const auto& v:model.mesh().vertices()) {
        p.appendFloat(v.position.x); p.appendFloat(v.position.y); p.appendFloat(v.position.z);
        n.appendFloat(v.normal.x); n.appendFloat(v.normal.y); n.appendFloat(v.normal.z);
        u0.appendFloat(v.textureCoordinates[0].x); u0.appendFloat(v.textureCoordinates[0].y);
        u1.appendFloat(v.textureCoordinates[1].x); u1.appendFloat(v.textureCoordinates[1].y);
    }
    for(auto index:model.mesh().indices()) i.appendUInt32(index);
    s.positionsChecksum=p.hex(); s.normalsChecksum=n.hex(); s.uv0Checksum=u0.hex();
    s.uv1Checksum=u1.hex(); s.indicesChecksum=i.hex();
    for(const auto& section:model.sections()) s.sections.push_back({section.firstIndex,section.indexCount});
    return s;
}
RenderBatchSnapshot SnapshotCapture::renderBatch(const assembly::ResolvedM2RenderBatch& r, const assets::RenderBatch& commonBatch, const assets::Material& m) {
    RenderBatchSnapshot s;
    s.nativeBatchIndex=r.nativeBatchIndex; s.sectionIndex=commonBatch.sectionIndex;
    s.priority=r.priority(); s.materialLayer=r.materialLayer();
    s.material={name(m.state.blendMode),m.state.twoSided,m.state.unlit,m.state.depthTest,m.state.depthWrite};
    auto& sh=s.shader;
    sh.nativeShaderId=r.shaderSelection.nativeShaderId; sh.textureCount=r.shaderSelection.textureCount;
    sh.vertexShader=wow::rendering::m2::vertexShaderName(r.shaderSelection.vertexShader);
    sh.pixelShader=wow::rendering::m2::pixelShaderName(r.shaderSelection.pixelShader);
    sh.edgeFade=r.coordinateLayout.edgeFade;
    for(std::size_t i=0;i<sh.vertexCoordinates.size();++i) sh.vertexCoordinates[i]=coordinates(r.coordinateLayout.coordinates[i]);
    sh.pixelCoordinateOutputs=r.pixelTraits.coordinateOutputs;
    sh.diffuse=dependencies(r.pixelTraits.diffuse); sh.discardAlpha=dependencies(r.pixelTraits.discardAlpha);
    sh.specular=dependencies(r.pixelTraits.specular); sh.canDiscard=r.pixelTraits.canDiscard;
    sh.allDependencies=dependencies(r.textureResolution.pixelShaderRecognized ? r.pixelTraits.allCalculationDependencies() : wow::rendering::m2::M2ShaderDependencies{});
    sh.effectivePreviewDependencies=dependencies(r.textureResolution.pixelShaderRecognized ? r.pixelTraits.effectivePreviewDependencies(r.resolvedMaterial.state.blendMode) : wow::rendering::m2::M2ShaderDependencies{});
    s.fullyResolved=r.hasResolvedRenderingMetadata();
    s.undeclaredCalculationTextureMask=r.textureResolution.undeclaredCalculationTextureMask;
    s.undeclaredPreviewTextureMask=r.textureResolution.undeclaredPreviewTextureMask;
    for(const auto& b:m.textureBindings) {
        TextureBindingSnapshot t;
        t.slot=b.slot; t.fileDataId=b.reference.fileDataId; t.filename=b.reference.filename;
        t.addressU=name(b.sampler.addressU); t.addressV=name(b.sampler.addressV);
        t.coordinates=coordinates(b.coordinates); t.diffuseUsage=usage(b.diffuseUsage);
        t.discardAlphaUsage=usage(b.discardAlphaUsage); t.specularUsage=usage(b.specularUsage);
        t.effectivePreviewUsage=usage(assets::PreviewPolicy::effectiveUsage(m, b)); s.textureBindings.push_back(std::move(t));
    }
    return s;
}
NativeResourceSnapshot SnapshotCapture::resource(const fs::path& root,const fs::path& file,std::string type,std::optional<std::uint32_t> id) {
    auto path= makeRelativePath(root,file);
    auto bytes=require(io::BinaryFile::load(file),file.string());
    return {path,std::move(type),id,bytes.size(),hash(bytes.data())};
}
TextureSnapshot SnapshotCapture::texture(const fs::path& root,const fs::path& file,std::optional<std::uint32_t> id) {
    using namespace formats::blp;
    TextureSnapshot s; s.relativePath= makeRelativePath(root,file); s.fileDataId=id;
    auto bytes=require(io::BinaryFile::load(file),file.string());
    auto t=require(BlpParser::parseOwned(std::move(bytes).releaseData()),file.string());
    const auto& h=t.header();
    s.magic=h.magic.toString(); s.contentType=name(h.type); s.encoding=name(h.encoding);
    s.alphaDepth=h.alphaDepth; s.alphaEncoding=h.alphaEncoding; s.hasMipmaps=h.hasMipmaps;
    s.width=h.width; s.height=h.height;
    for(const auto& mip:t.mipmaps()) {
        auto image=require(BlpDecoder::decodeMipmap(t,mip.level),file.string()+" mip "+std::to_string(mip.level));
        s.mipmaps.push_back({mip.level,image.width(),image.height(),image.dataSize(),hash(image.data())});
    }
    return s;
}
RegressionSnapshot SnapshotCapture::capture(const fs::path& root,const fs::path& modelPath,const fs::path& manifestPath,const fs::path& output) {
    if(modelPath.is_absolute() || manifestPath.is_absolute()) throw std::runtime_error("Expected relative input paths");
    auto model=root/modelPath; auto manifest=root/manifestPath;
    RegressionSnapshot s; s.modelRelativePath= makeRelativePath(root,model); (void)makeRelativePath(root,manifest);
    loaders::AssetLoadingContext context;
    auto loaded=require(sources::wowexport::WowExportModelLoader::load(model,manifest,root,context),model.string());
    const auto& r=loaded.resolvedModel;
    s.assetName=r.model.name(); s.geometry=geometry(r.model);
    s.nativeResources.push_back(resource(root,model,"M2",idOrNull(loaded.manifest.fileDataId)));
    s.nativeResources.push_back(resource(root,manifest,"Manifest"));
    s.nativeResources.push_back(resource(root,loaded.skinPath,"SKIN",idOrNull(loaded.skinFileDataId)));
    if(r.model.renderBatches().size()!=r.resolvedRenderBatches.size()) throw std::runtime_error("Render batch count mismatch");
    std::map<std::pair<std::optional<std::uint32_t>,std::string>,fs::path> textures;
    for(std::size_t i=0;i<r.resolvedRenderBatches.size();++i) {
        const auto& b=r.resolvedRenderBatches[i];
        const auto& commonBatch=r.model.renderBatches()[i];
        const auto& material=r.model.materials()[commonBatch.materialIndex];
        if(b.nativeBatchIndex != i || b.nativeTextureUnit().skinSectionIndex != commonBatch.sectionIndex) throw std::runtime_error("Resolved/effective render batch mismatch");
        s.renderBatches.push_back(renderBatch(b, commonBatch, material));
        for(const auto& binding:material.textureBindings) {
            const auto& ref=binding.reference;
            fs::path path;
            if(ref.hasFileDataId()) path=require(loaded.resourceIndex->resolve(*ref.fileDataId),"Texture resolution");
            else if(ref.hasFilename()) path=root/ref.filename;
            else throw std::runtime_error("Texture binding has no identity");
            textures.emplace(std::make_pair(ref.fileDataId, makeRelativePath(root,path)),path);
        }
    }
    for(const auto& [key,path]:textures) {
        s.nativeResources.push_back(resource(root,path,"BLP",key.first));
        s.textures.push_back(texture(root,path,key.first));
    }
    std::sort(s.nativeResources.begin(),s.nativeResources.end(),[](const auto& a,const auto& b){return std::tie(a.relativePath,a.fileDataId)<std::tie(b.relativePath,b.fileDataId);});
    if(!fs::create_directories(output)) throw std::runtime_error("Output directory must be new: "+output.string());
    exporters::ObjModelExportOptions options; options.filenameStem=model.stem().string();
    auto report=require(exporters::ObjModelExporter::exportModel(r.model,context,output,options),"OBJ export");
    for(const auto& entry:fs::recursive_directory_iterator(output)) {
        if(!entry.is_regular_file()) continue;
        auto ext=entry.path().extension().string();
        if(ext!=".obj" && ext!=".mtl" && ext!=".tga") throw std::runtime_error("Unexpected export file: "+entry.path().string());
        auto f=resource(output,entry.path(),ext.substr(1));
        s.exports.files.push_back({f.relativePath,f.resourceType,f.sizeBytes,f.checksum});
    }
    if(s.exports.files.size()!=2+report.textureCount()) throw std::runtime_error("Export inventory count mismatch");
    std::sort(s.exports.files.begin(),s.exports.files.end(),[](const auto& a,const auto& b){return a.relativePath<b.relativePath;});
    return s;
}
}
