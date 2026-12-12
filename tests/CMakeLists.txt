include(FetchContent)

# Ensure GoogleTest uses the same MSVC runtime
# configuration as our project.
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)

FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG v1.17.0
    GIT_SHALLOW TRUE
)

FetchContent_MakeAvailable(googletest)

add_subdirectory(regression)

add_executable(wow_asset_tests
    tools/InspectorCliTests.cpp
    ${PROJECT_SOURCE_DIR}/tools/asset_inspector/NativeObjExportDiagnostics.cpp
    assets/StaticMeshTests.cpp
    assets/ImageTests.cpp
    assets/TextureAssetTests.cpp
    assets/MeshSectionTests.cpp
    assets/MaterialStateTests.cpp
    assets/TextureReferenceTests.cpp
    assets/TextureSamplerStateTests.cpp
    assets/TextureCoordinateBindingTests.cpp
    assets/TextureChannelUsageTests.cpp
    assets/TextureBindingTests.cpp
    assets/RenderBatchTests.cpp
    assets/ModelAssetTests.cpp
    assembly/M2MeshAssemblerTests.cpp
    assembly/M2SectionAssemblerTests.cpp
    rendering/m2/M2MaterialResolverTests.cpp
    rendering/m2/M2TextureResolverTests.cpp
    rendering/m2/M2CommonMaterialResolverTests.cpp
    rendering/m2/M2CommonShaderResolverTests.cpp
    rendering/m2/M2ShaderResolverTests.cpp
    rendering/m2/M2ShaderNamesTests.cpp
    rendering/m2/M2VertexCoordinateLayoutTests.cpp
    rendering/m2/M2VertexCoordinateResolverTests.cpp
    rendering/m2/M2ShaderDependenciesTests.cpp
    rendering/m2/M2PixelShaderTraitsTests.cpp
    rendering/m2/M2PixelShaderTraitsResolverTests.cpp
    rendering/m2/M2TextureBindingResolverTests.cpp
    assembly/M2RenderBatchResolverTests.cpp
    assembly/M2ModelAssemblerTests.cpp
    formats/obj/ObjWriterTests.cpp
    exporters/ObjMaterialMapperTests.cpp
    exporters/ObjMaterialWriterTests.cpp
    exporters/ObjTextureExporterTests.cpp
    exporters/ObjModelExporterTests.cpp
    formats/obj/MtlWriterTests.cpp
    core/ResultTests.cpp
    core/ErrorTests.cpp
    math/Vector2Tests.cpp
    math/Vector3Tests.cpp
    math/BoundingBoxTests.cpp
    io/ArrayDescriptorTests.cpp
    io/ArrayParserTests.cpp
    io/ArrayValidationTests.cpp
    io/BinaryFileTests.cpp
    io/BinaryMathReaderTests.cpp
    io/PathUtilsTests.cpp
    io/BinaryReaderTests.cpp
    io/FourCCTests.cpp
    io/ChunkReaderTests.cpp
    loaders/AssetLoadingContextTests.cpp
    loaders/M2ModelLoaderTests.cpp
    sources/wowexport/WowExportModelLoaderTests.cpp
    formats/codecs/BcLayoutTests.cpp
    formats/codecs/BcDecoderTests.cpp
    formats/codecs/BcImageDecoderTests.cpp
    formats/blp/BlpParserTests.cpp
    formats/blp/BlpTextureTests.cpp
    formats/blp/BlpDecoderTests.cpp
    formats/tga/TgaWriterTests.cpp
    formats/m2/M2ContainerParserTests.cpp
    formats/m2/M2HeaderParserTests.cpp
    formats/m2/M2VertexParserTests.cpp
    formats/m2/skin/SkinHeaderParserTests.cpp
    formats/m2/skin/SkinTopologyParserTests.cpp
    formats/m2/skin/SkinSubmeshParserTests.cpp
    formats/m2/skin/SkinTextureUnitParserTests.cpp
    formats/m2/M2MaterialParserTests.cpp
    formats/m2/M2TextureParserTests.cpp
    formats/m2/M2LookupParserTests.cpp
    resource_management/ResourceCacheTests.cpp
    resource_management/ResourceProviderTests.cpp
    resource_management/AssetResourceIndexTests.cpp
    sources/wowexport/WowExportManifestLoaderTests.cpp
    regression/ChecksumTests.cpp
    regression/SnapshotSerializerTests.cpp
    regression/SnapshotCaptureTests.cpp
    regression/SnapshotComparisonTests.cpp
)

target_include_directories(wow_asset_tests PRIVATE "${PROJECT_SOURCE_DIR}/tools/asset_inspector")

target_link_libraries(wow_asset_tests PRIVATE
    wow::assets
    wow::regression_support
    nlohmann_json::nlohmann_json
    GTest::gtest_main
)

include(GoogleTest)

gtest_discover_tests(wow_asset_tests)
# Real-asset tests are opt-in and require the unit-test infrastructure.
option(WOW_BUILD_INTEGRATION_TESTS "Build real-asset regression tests" OFF)
set(WOW_REGRESSION_ASSET_ROOT "${PROJECT_SOURCE_DIR}/resources/models/wow.export"
    CACHE PATH "Root of native wow.export assets")
if(WOW_BUILD_INTEGRATION_TESTS)
    add_subdirectory(integration)
endif()
