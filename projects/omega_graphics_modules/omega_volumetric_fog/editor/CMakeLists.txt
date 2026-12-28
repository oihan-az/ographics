if(TARGET omega_volumetric_fog_editor)
    return()
endif()
og_resolve(omega_volumetric_fog "0.1.0")

add_library(omega_volumetric_fog_editor STATIC)
add_library(omega_volumetric_fog_editor::omega_volumetric_fog_editor ALIAS omega_volumetric_fog_editor)
target_compile_features(omega_volumetric_fog_editor PUBLIC cxx_std_20)
target_include_directories(omega_volumetric_fog_editor PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include" PRIVATE "${omega_editor_SOURCE_DIR}/include")
target_sources(omega_volumetric_fog_editor PRIVATE
    src/icons.cpp
    src/render_feature_editor/editors/volumetric_fog_editor.cpp
    src/render_feature_editor/register_render_feature_editors.cpp
    src/rendering/volumetric_fog_visualization.cpp
    src/volumetric_fog_editor_module.cpp
)
target_link_libraries(omega_volumetric_fog_editor PUBLIC omega_volumetric_fog::omega_volumetric_fog PRIVATE
    omega_engine::omega_engine omega_importing::omega_importing omega_editor_ui omega_editor_preview glm::glm
)
og_stage_module_shaders(omega_editor omega_volumetric_fog)
get_target_property(_fog omega_volumetric_fog::omega_volumetric_fog OG_SHADER_SOURCE_DIR)
get_target_property(_shadows omega_shadows::omega_shadows OG_SHADER_SOURCE_DIR)
og_compile_shaders(omega_volumetric_fog_editor BACKEND "${OMEGA_EDITOR_GRAPHICS_BACKEND}" INCLUDE_DIRS "${_fog}" "${_shadows}")
og_stage_module_shaders(omega_editor omega_volumetric_fog_editor)

add_library(omega_volumetric_fog_plugin MODULE "${omega_editor_SOURCE_DIR}/src/editor_plugin_entry.cpp")
target_compile_definitions(omega_volumetric_fog_plugin PRIVATE OMEGA_PLUGIN_FACTORY=volumetric_fog_editor_module)
target_link_libraries(omega_volumetric_fog_plugin PRIVATE omega_volumetric_fog_editor omega_editor_sdk)
omega_stage_editor_plugin(omega_volumetric_fog_plugin)
