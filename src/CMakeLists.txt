add_library(wow_asset_library STATIC
    assets/Image.cpp
    assets/TextureAsset.cpp
    assets/StaticMesh.cpp
    assets/ModelAsset.cpp
    assembly/M2MeshAssembler.cpp
    assembly/M2SectionAssembler.cpp
    rendering/m2/M2MaterialResolver.cpp
    rendering/m2/M2TextureResolver.cpp
    rendering/m2/M2CommonMaterialResolver.cpp
    rendering/m2/M2CommonShaderResolver.cpp
    rendering/m2/M2ShaderResolver.cpp
    rendering/m2/M2VertexCoordinateResolver.cpp
    rendering/m2/M2PixelShaderTraitsResolver.cpp
    rendering/m2/M2TextureBindingResolver.cpp
    assembly/M2RenderBatchResolver.cpp
    assembly/M2ModelAssembler.cpp
    formats/obj/ObjWriter.cpp
    exporters/ObjMaterialMapper.cpp
    formats/obj/MtlWriter.cpp
    exporters/ObjTextureExporter.cpp
    exporters/ObjModelExporter.cpp
    exporters/m2/M2ObjExportCompatibility.cpp
    io/BinaryFile.cpp
    io/BinaryReader.cpp
    io/BinaryMathReader.cpp
    io/PathUtils.cpp
    io/ChunkReader.cpp
    loaders/TextureLoader.cpp
    loaders/M2Dependencies.cpp
    loaders/M2ModelLoader.cpp
    sources/wowexport/WowExportModelLoader.cpp
    formats/codecs/BcDecoder.cpp
    formats/blp/BlpParser.cpp
    formats/blp/BlpTexture.cpp
    formats/blp/BlpDecoder.cpp
    formats/tga/TgaWriter.cpp
    formats/m2/M2NativeData.cpp
    formats/m2/skin/SkinNativeData.cpp
    formats/m2/M2Container.cpp

    io/ArrayDescriptor.cpp
    formats/m2/M2Header.cpp
    formats/m2/M2Vertex.cpp
    formats/m2/skin/SkinHeader.cpp
    formats/m2/skin/SkinTopology.cpp
    formats/m2/skin/SkinSubmesh.cpp
    formats/m2/skin/SkinTextureUnit.cpp
    formats/m2/M2Material.cpp
    formats/m2/M2Texture.cpp
    formats/m2/M2Lookup.cpp
    resource_management/FilesystemResourceProvider.cpp
    resource_management/AssetResourceIndex.cpp
    sources/wowexport/WowExportManifestLoader.cpp
)

add_library(wow::assets ALIAS wow_asset_library)

target_include_directories(wow_asset_library PUBLIC
    ${PROJECT_SOURCE_DIR}/include
)

target_compile_features(wow_asset_library PUBLIC
    cxx_std_20
)

target_link_libraries(
    wow_asset_library
    PRIVATE
        nlohmann_json::nlohmann_json
)
