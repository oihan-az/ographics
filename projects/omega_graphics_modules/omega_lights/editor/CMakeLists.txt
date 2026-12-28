if(TARGET omega_lights_editor)
    return()
endif()
og_resolve(omega_lights "0.1.0")

add_library(omega_lights_editor STATIC)
add_library(omega_lights_editor::omega_lights_editor ALIAS omega_lights_editor)
target_compile_features(omega_lights_editor PUBLIC cxx_std_20)
target_include_directories(omega_lights_editor PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include" PRIVATE "${omega_editor_SOURCE_DIR}/include")
target_sources(omega_lights_editor PRIVATE
    src/icons.cpp
    src/component_editor/editors/directional_light_editor.cpp
    src/component_editor/editors/point_light_editor.cpp
    src/component_editor/editors/spot_light_editor.cpp
    src/component_editor/register_lights_component_editors.cpp
    src/component_highlight/highlights/directional_light_highlight.cpp
    src/component_highlight/highlights/point_light_highlight.cpp
    src/component_highlight/highlights/spot_light_highlight.cpp
    src/component_highlight/register_component_highlights.cpp
    src/lights_editor_module.cpp
)
target_link_libraries(omega_lights_editor PUBLIC omega_lights::omega_lights PRIVATE
    omega_engine::omega_engine omega_importing::omega_importing omega_editor_ui omega_editor_preview glm::glm
)

add_library(omega_lights_plugin MODULE "${omega_editor_SOURCE_DIR}/src/editor_plugin_entry.cpp")
target_compile_definitions(omega_lights_plugin PRIVATE OMEGA_PLUGIN_FACTORY=lights_editor_module)
target_link_libraries(omega_lights_plugin PRIVATE omega_lights_editor omega_editor_sdk)
omega_stage_editor_plugin(omega_lights_plugin)
