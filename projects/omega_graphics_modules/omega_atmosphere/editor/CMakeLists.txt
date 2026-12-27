if(TARGET omega_atmosphere_editor)
    return()
endif()
og_resolve(omega_atmosphere "0.1.0")

add_library(omega_atmosphere_editor STATIC)
add_library(omega_atmosphere_editor::omega_atmosphere_editor ALIAS omega_atmosphere_editor)
target_compile_features(omega_atmosphere_editor PUBLIC cxx_std_20)
target_include_directories(omega_atmosphere_editor PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include" PRIVATE "${omega_editor_SOURCE_DIR}/include")
target_sources(omega_atmosphere_editor PRIVATE
    src/atmosphere_editor_module.cpp
    src/render_feature_editor/editors/atmosphere_editor.cpp
    src/rendering/atmosphere_visualization.cpp
)
target_link_libraries(omega_atmosphere_editor PUBLIC omega_atmosphere::omega_atmosphere PRIVATE
    omega_engine::omega_engine omega_importing::omega_importing omega_editor_ui omega_editor_preview glm::glm
)
og_stage_module_shaders(omega_editor omega_atmosphere)
get_target_property(_graphics omega_graphics::omega_graphics OG_SHADER_SOURCE_DIR)
get_target_property(_lights omega_lights::omega_lights OG_SHADER_SOURCE_DIR)
get_target_property(_atmosphere omega_atmosphere::omega_atmosphere OG_SHADER_SOURCE_DIR)
og_compile_shaders(omega_atmosphere_editor BACKEND "${OMEGA_EDITOR_GRAPHICS_BACKEND}" INCLUDE_DIRS "${_graphics}" "${_lights}" "${_atmosphere}")
og_stage_module_shaders(omega_editor omega_atmosphere_editor)

add_library(omega_atmosphere_plugin MODULE "${omega_editor_SOURCE_DIR}/src/editor_plugin_entry.cpp")
target_compile_definitions(omega_atmosphere_plugin PRIVATE OMEGA_PLUGIN_FACTORY=atmosphere_editor_module)
target_link_libraries(omega_atmosphere_plugin PRIVATE omega_atmosphere_editor omega_editor_sdk)
omega_stage_editor_plugin(omega_atmosphere_plugin)
