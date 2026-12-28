if(TARGET omega_shadows_editor)
    return()
endif()
if(NOT TARGET omega_opaque_material_editor)
    add_subdirectory("../../omega_opaque_material/editor" "omega_opaque_material")
endif()
if(NOT TARGET omega_lights_editor)
    add_subdirectory("../../omega_lights/editor" "omega_lights")
endif()
og_resolve(omega_shadows "0.1.0")

add_library(omega_shadows_editor STATIC)
add_library(omega_shadows_editor::omega_shadows_editor ALIAS omega_shadows_editor)
target_compile_features(omega_shadows_editor PUBLIC cxx_std_20)
target_include_directories(omega_shadows_editor PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include" PRIVATE "${omega_editor_SOURCE_DIR}/include")
target_sources(omega_shadows_editor PRIVATE
    src/icons.cpp
    src/component_editor/editors/directional_shadow_editor.cpp
    src/component_editor/editors/point_shadow_editor.cpp
    src/component_editor/editors/shadow_caster_editor.cpp
    src/component_editor/editors/spot_shadow_editor.cpp
    src/component_editor/register_shadows_component_editors.cpp
    src/render_feature_editor/editors/shadow_map_gen_editor.cpp
    src/render_feature_editor/register_render_feature_editors.cpp
    src/rendering/register_debug_visualizations.cpp
    src/rendering/shadow_cascade_visualization.cpp
    src/shadows_editor_module.cpp
)
target_link_libraries(omega_shadows_editor PUBLIC omega_shadows::omega_shadows PRIVATE
    omega_lights_editor::omega_lights_editor
    omega_engine::omega_engine omega_importing::omega_importing omega_editor_ui omega_editor_preview glm::glm
)
og_stage_module_shaders(omega_editor omega_shadows)
get_target_property(_opaque_material omega_opaque_material::omega_opaque_material OG_SHADER_SOURCE_DIR)
get_target_property(_lights omega_lights::omega_lights OG_SHADER_SOURCE_DIR)
get_target_property(_shadows omega_shadows::omega_shadows OG_SHADER_SOURCE_DIR)
og_compile_shaders(omega_shadows_editor BACKEND "${OMEGA_EDITOR_GRAPHICS_BACKEND}" INCLUDE_DIRS "${_opaque_material}" "${_lights}" "${_shadows}")
og_stage_module_shaders(omega_editor omega_shadows_editor)

add_library(omega_shadows_plugin MODULE "${omega_editor_SOURCE_DIR}/src/editor_plugin_entry.cpp")
target_compile_definitions(omega_shadows_plugin PRIVATE OMEGA_PLUGIN_FACTORY=shadows_editor_module)
target_link_libraries(omega_shadows_plugin PRIVATE omega_shadows_editor omega_editor_sdk)
omega_stage_editor_plugin(omega_shadows_plugin)
