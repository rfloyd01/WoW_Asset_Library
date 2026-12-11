add_library(wow_asset_library STATIC
    assets/Image.cpp
    assets/StaticMesh.cpp
    assets/ModelAsset.cpp
    assembly/M2MeshAssembler.cpp
    assembly/M2SectionAssembler.cpp
    assembly/M2MaterialResolver.cpp
    assembly/M2TextureResolver.cpp
    assembly/M2ShaderResolver.cpp
    assembly/M2VertexCoordinateResolver.cpp
    assembly/M2PixelShaderTraitsResolver.cpp
    assembly/M2TextureBindingResolver.cpp
    assembly/M2RenderBatchResolver.cpp
    assembly/M2ModelAssembler.cpp
    exporters/ObjWriter.cpp
    exporters/ObjMaterialMapper.cpp
    exporters/MtlWriter.cpp
    exporters/ObjTextureExporter.cpp
    exporters/ObjModelExporter.cpp
    io/BinaryFile.cpp
    io/BinaryReader.cpp
    io/BinaryMathReader.cpp
    io/PathUtils.cpp
    io/ChunkReader.cpp
    loaders/M2ModelLoader.cpp
    loaders/WowExportModelLoader.cpp
    formats/codecs/BcDecoder.cpp
    formats/blp/BlpParser.cpp
    formats/blp/BlpTexture.cpp
    formats/blp/BlpDecoder.cpp
    formats/tga/TgaWriter.cpp
    formats/m2/M2Container.cpp
    formats/m2/M2ContainerParser.cpp
    io/ArrayDescriptor.cpp
    formats/m2/M2HeaderParser.cpp
    formats/m2/M2VertexParser.cpp
    formats/skin/SkinHeaderParser.cpp
    formats/skin/SkinTopology.cpp
    formats/skin/SkinTopologyParser.cpp
    formats/skin/SkinSubmeshParser.cpp
    formats/skin/SkinTextureUnitParser.cpp
    formats/m2/M2MaterialParser.cpp
    formats/m2/M2TextureParser.cpp
    formats/m2/M2LookupParser.cpp
    resources/AssetResourceIndex.cpp
    resources/WowExportManifestLoader.cpp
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