if(TARGET omega_ibl_editor)
    return()
endif()
og_resolve(omega_ibl "0.1.0")

add_library(omega_ibl_editor STATIC)
add_library(omega_ibl_editor::omega_ibl_editor ALIAS omega_ibl_editor)
target_compile_features(omega_ibl_editor PUBLIC cxx_std_20)
target_include_directories(omega_ibl_editor PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include" PRIVATE "${omega_editor_SOURCE_DIR}/include")
target_sources(omega_ibl_editor PRIVATE
    src/ibl_editor_module.cpp
    src/rendering/ibl_visualization.cpp
)
target_link_libraries(omega_ibl_editor PUBLIC omega_ibl::omega_ibl PRIVATE
    omega_engine::omega_engine omega_importing::omega_importing omega_editor_ui omega_editor_preview glm::glm
)
og_stage_module_shaders(omega_editor omega_ibl)
get_target_property(_graphics omega_graphics::omega_graphics OG_SHADER_SOURCE_DIR)
get_target_property(_ibl omega_ibl::omega_ibl OG_SHADER_SOURCE_DIR)
og_compile_shaders(omega_ibl_editor BACKEND "${OMEGA_EDITOR_GRAPHICS_BACKEND}" INCLUDE_DIRS "${_graphics}" "${_ibl}")
og_stage_module_shaders(omega_editor omega_ibl_editor)

add_library(omega_ibl_plugin MODULE "${omega_editor_SOURCE_DIR}/src/editor_plugin_entry.cpp")
target_compile_definitions(omega_ibl_plugin PRIVATE OMEGA_PLUGIN_FACTORY=ibl_editor_module)
target_link_libraries(omega_ibl_plugin PRIVATE omega_ibl_editor omega_editor_sdk)
omega_stage_editor_plugin(omega_ibl_plugin)
