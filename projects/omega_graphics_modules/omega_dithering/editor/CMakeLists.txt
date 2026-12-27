if(TARGET omega_dithering_editor)
    return()
endif()
og_resolve(omega_dithering "0.1.0")

add_library(omega_dithering_editor STATIC)
add_library(omega_dithering_editor::omega_dithering_editor ALIAS omega_dithering_editor)
target_compile_features(omega_dithering_editor PUBLIC cxx_std_20)
target_include_directories(omega_dithering_editor PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include" PRIVATE "${omega_editor_SOURCE_DIR}/include")
target_sources(omega_dithering_editor PRIVATE
    src/dithering_editor_module.cpp
)
target_link_libraries(omega_dithering_editor PUBLIC omega_dithering::omega_dithering PRIVATE
    omega_engine::omega_engine omega_importing::omega_importing omega_editor_ui omega_editor_preview glm::glm
)
og_stage_module_shaders(omega_editor omega_dithering)

add_library(omega_dithering_plugin MODULE "${omega_editor_SOURCE_DIR}/src/editor_plugin_entry.cpp")
target_compile_definitions(omega_dithering_plugin PRIVATE OMEGA_PLUGIN_FACTORY=dithering_editor_module)
target_link_libraries(omega_dithering_plugin PRIVATE omega_dithering_editor omega_editor_sdk)
omega_stage_editor_plugin(omega_dithering_plugin)
