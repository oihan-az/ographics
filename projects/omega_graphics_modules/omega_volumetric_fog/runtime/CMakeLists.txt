cmake_minimum_required(VERSION 3.25)
include("${CMAKE_CURRENT_LIST_DIR}/cmake/Module.cmake")
og_prepare("${CMAKE_CURRENT_SOURCE_DIR}")
project(omega_volumetric_fog VERSION "${OG_MODULE_VERSION}" LANGUAGES CXX)

og_require_dependencies()

add_library(omega_volumetric_fog STATIC)
og_register(omega_volumetric_fog)
target_include_directories(omega_volumetric_fog PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)
target_sources(omega_volumetric_fog PRIVATE
    src/features/volumetric/volumetric_fog_feature.cpp
    src/settings_io.cpp
    src/volumetric_fog_runtime.cpp
)
target_link_libraries(omega_volumetric_fog PUBLIC
    omega_graphics::omega_graphics
    omega_lights::omega_lights
    omega_shadows::omega_shadows
)
find_package(glm CONFIG REQUIRED)
target_link_libraries(omega_volumetric_fog PRIVATE glm::glm)

include(GNUInstallDirs)
include(cmake/Shaders.cmake)
get_target_property(_graphics omega_graphics::omega_graphics OG_SHADER_SOURCE_DIR)
get_target_property(_lights omega_lights::omega_lights OG_SHADER_SOURCE_DIR)
get_target_property(_shadows omega_shadows::omega_shadows OG_SHADER_SOURCE_DIR)
og_compile_shaders(omega_volumetric_fog BACKEND VULKAN INCLUDE_DIRS "${_graphics}" "${_lights}" "${_shadows}")
get_target_property(_shader_output omega_volumetric_fog OG_SHADER_OUTPUT_DIR)
install(DIRECTORY "${_shader_output}/" DESTINATION "${CMAKE_INSTALL_DATADIR}/omega_volumetric_fog/shaders/$<CONFIG>" FILES_MATCHING PATTERN "*.spv")
install(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/assets/shaders/" DESTINATION "${CMAKE_INSTALL_DATADIR}/omega_volumetric_fog/shader-source")


og_install_library(omega_volumetric_fog)
og_add_optional_targets()
