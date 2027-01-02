cmake_minimum_required(VERSION 3.25)
include("${CMAKE_CURRENT_LIST_DIR}/cmake/Module.cmake")
og_prepare("${CMAKE_CURRENT_SOURCE_DIR}")
project(omega_pbr VERSION "${OG_MODULE_VERSION}" LANGUAGES CXX)

og_require_dependencies()

add_library(omega_pbr STATIC)
og_register(omega_pbr)
target_include_directories(omega_pbr PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)
target_sources(omega_pbr PRIVATE
    src/pipelines/pbr_pipeline/pbr_component_serializers.cpp
    src/pipelines/pbr_pipeline/pbr_pipeline.cpp
    src/pipelines/pbr_pipeline/pbr_pipeline_configuration.cpp
    src/pipelines/pbr_pipeline/pbr_pipeline_runtime.cpp
    src/pipelines/pbr_pipeline/pbr_runtime_module.cpp
 "src/pipelines/pbr_pipeline/pbr_scene_collection.cpp" "src/pipelines/pbr_pipeline/pbr_scene_data_feature.cpp")
target_link_libraries(omega_pbr PUBLIC
    omega_graphics::omega_graphics
    omega_lights::omega_lights
    omega_shadows::omega_shadows
    omega_atmosphere::omega_atmosphere
    omega_ibl::omega_ibl
    omega_volumetric_fog::omega_volumetric_fog
    omega_tone_mapping::omega_tone_mapping
    omega_dithering::omega_dithering
    omega_pbr_surface::omega_pbr_surface
)
find_package(glm CONFIG REQUIRED)
target_link_libraries(omega_pbr PRIVATE glm::glm)

include(GNUInstallDirs)

include(cmake/Shaders.cmake)
get_target_property(_graphics_shaders omega_graphics::omega_graphics OG_SHADER_SOURCE_DIR)
og_compile_shaders(omega_pbr BACKEND VULKAN INCLUDE_DIRS "${_graphics_shaders}")
get_target_property(_shader_output omega_pbr OG_SHADER_OUTPUT_DIR)
install(DIRECTORY "${_shader_output}/" DESTINATION "${CMAKE_INSTALL_DATADIR}/omega_pbr/shaders/$<CONFIG>"
        FILES_MATCHING PATTERN "*.spv")
install(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/assets/shaders/" DESTINATION "${CMAKE_INSTALL_DATADIR}/omega_pbr/shader-source")

og_install_library(omega_pbr)
og_add_optional_targets()
