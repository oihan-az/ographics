if(TARGET omega_tone_mapping_editor)
    return()
endif()
og_resolve(omega_tone_mapping "0.1.0")

add_library(omega_tone_mapping_editor STATIC)
add_library(omega_tone_mapping_editor::omega_tone_mapping_editor ALIAS omega_tone_mapping_editor)
target_compile_features(omega_tone_mapping_editor PUBLIC cxx_std_20)
target_include_directories(omega_tone_mapping_editor PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include" PRIVATE "${omega_editor_SOURCE_DIR}/include")
target_sources(omega_tone_mapping_editor PRIVATE
    src/icons.cpp
    src/tone_mapping_editor_module.cpp
    src/rendering/tone_mapping_visualization.cpp
)
target_link_libraries(omega_tone_mapping_editor PUBLIC omega_tone_mapping::omega_tone_mapping PRIVATE
    omega_engine::omega_engine omega_importing::omega_importing omega_editor_ui omega_editor_preview glm::glm
)
og_stage_module_shaders(omega_editor omega_tone_mapping)
get_target_property(_tone_mapping omega_tone_mapping::omega_tone_mapping OG_SHADER_SOURCE_DIR)
og_compile_shaders(omega_tone_mapping_editor BACKEND "${OMEGA_EDITOR_GRAPHICS_BACKEND}" INCLUDE_DIRS "${_tone_mapping}")
og_stage_module_shaders(omega_editor omega_tone_mapping_editor)

add_library(omega_tone_mapping_plugin MODULE "${omega_editor_SOURCE_DIR}/src/editor_plugin_entry.cpp")
target_compile_definitions(omega_tone_mapping_plugin PRIVATE OMEGA_PLUGIN_FACTORY=tone_mapping_editor_module)
target_link_libraries(omega_tone_mapping_plugin PRIVATE omega_tone_mapping_editor omega_editor_sdk)
omega_stage_editor_plugin(omega_tone_mapping_plugin)
