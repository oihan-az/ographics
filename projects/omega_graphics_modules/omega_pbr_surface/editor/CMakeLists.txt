if(TARGET omega_pbr_surface_editor)
    return()
endif()
if(NOT TARGET omega_opaque_material_editor)
    add_subdirectory("../../omega_opaque_material/editor" "omega_opaque_material")
endif()
og_resolve(omega_pbr_surface "0.1.0")

add_library(omega_pbr_surface_editor STATIC)
add_library(omega_pbr_surface_editor::omega_pbr_surface_editor ALIAS omega_pbr_surface_editor)
target_compile_features(omega_pbr_surface_editor PUBLIC cxx_std_20)
target_include_directories(omega_pbr_surface_editor PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include" PRIVATE "${omega_editor_SOURCE_DIR}/include")
target_sources(omega_pbr_surface_editor PRIVATE
    src/asset_authoring/authorers/pbr_opaque_material_authoring.cpp
    src/assimp/materials/pbr_opaque_material_reader.cpp
    src/component_editor/editors/pbr_opaque_renderable_editor.cpp
    src/component_editor/register_pbr_surface_component_editors.cpp
    src/material_editor/editors/pbr_opaque_material_editor.cpp
    src/material_editor/register_material_editors.cpp
    src/model/materials/pbr_opaque_model_material.cpp
    src/pbr_surface_editor_module.cpp
    src/rendering/surface_visualization.cpp
    src/rendering/constant_cubemap_feature.cpp
    src/rendering/create_preview_pipeline.cpp
    src/rendering/empty_shadow_data_feature.cpp
    src/rendering/pipelines/pbr_preview_pipeline.cpp
    src/rendering/providers/pbr_opaque_prefab_preview.cpp
    src/rendering/providers/pbr_opaque_preview_provider.cpp
    src/rendering/register_preview_providers.cpp
    src/rendering/static_light_data_feature.cpp
)
target_link_libraries(omega_pbr_surface_editor PUBLIC omega_pbr_surface::omega_pbr_surface omega_opaque_material_editor::omega_opaque_material_editor PRIVATE
    omega_engine::omega_engine omega_importing::omega_importing omega_editor_ui omega_editor_preview glm::glm
)
og_stage_module_shaders(omega_editor omega_pbr_surface)
set(_surface_shader_dirs)
foreach(_module IN ITEMS omega_pbr_surface omega_opaque_material omega_lights omega_shadows omega_ibl)
    get_target_property(_dir ${_module}::${_module} OG_SHADER_SOURCE_DIR)
    list(APPEND _surface_shader_dirs "${_dir}")
endforeach()
og_compile_shaders(omega_pbr_surface_editor BACKEND "${OMEGA_EDITOR_GRAPHICS_BACKEND}"
                   INCLUDE_DIRS ${_surface_shader_dirs})
og_stage_module_shaders(omega_editor omega_pbr_surface_editor)

add_library(omega_pbr_surface_plugin MODULE "${omega_editor_SOURCE_DIR}/src/editor_plugin_entry.cpp")
target_compile_definitions(omega_pbr_surface_plugin PRIVATE OMEGA_PLUGIN_FACTORY=pbr_surface_editor_module)
target_link_libraries(omega_pbr_surface_plugin PRIVATE omega_pbr_surface_editor omega_editor_sdk)
omega_stage_editor_plugin(omega_pbr_surface_plugin)
