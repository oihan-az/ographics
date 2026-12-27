if(TARGET omega_opaque_material_editor)
    return()
endif()
og_resolve(omega_opaque_material "0.1.0")

add_library(omega_opaque_material_editor STATIC)
add_library(omega_opaque_material_editor::omega_opaque_material_editor ALIAS omega_opaque_material_editor)
target_compile_features(omega_opaque_material_editor PUBLIC cxx_std_20)
target_include_directories(omega_opaque_material_editor PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include" PRIVATE "${omega_editor_SOURCE_DIR}/include")
target_sources(omega_opaque_material_editor PRIVATE
    src/asset_authoring/authorers/opaque_material_authoring.cpp
    src/assimp/materials/opaque_material_reader.cpp
    src/material_editor/editors/opaque_material_editor.cpp
    src/model/materials/opaque_model_material.cpp
    src/opaque_material_editor_module.cpp
)
target_link_libraries(omega_opaque_material_editor PUBLIC omega_opaque_material::omega_opaque_material PRIVATE
    omega_engine::omega_engine omega_importing::omega_importing omega_editor_ui omega_editor_preview glm::glm
)

add_library(omega_opaque_material_plugin MODULE "${omega_editor_SOURCE_DIR}/src/editor_plugin_entry.cpp")
target_compile_definitions(omega_opaque_material_plugin PRIVATE OMEGA_PLUGIN_FACTORY=opaque_material_editor_module)
target_link_libraries(omega_opaque_material_plugin PRIVATE omega_opaque_material_editor omega_editor_sdk)
omega_stage_editor_plugin(omega_opaque_material_plugin)
