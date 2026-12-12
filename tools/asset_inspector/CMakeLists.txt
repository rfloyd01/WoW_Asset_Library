add_executable(wow_asset_inspector
    main.cpp
    BlpInspector.cpp
    BlpInventory.cpp
    M2Inspector.cpp
    SkinInspector.cpp
    M2ObjExporter.cpp
    ModelInspector.cpp
    ManifestInspector.cpp
    ModelObjExporter.cpp
    NativeObjExportDiagnostics.cpp
)

target_link_libraries(wow_asset_inspector PRIVATE
    wow::assets
)

target_compile_definitions(wow_asset_inspector PRIVATE
    WOW_RESOURCE_DIR="${PROJECT_SOURCE_DIR}/resources"
)