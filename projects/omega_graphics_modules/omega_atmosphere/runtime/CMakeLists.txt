cmake_minimum_required(VERSION 3.25)
include("${CMAKE_CURRENT_LIST_DIR}/cmake/Module.cmake")
og_prepare("${CMAKE_CURRENT_SOURCE_DIR}")
project(omega_atmosphere VERSION "${OG_MODULE_VERSION}" LANGUAGES CXX)

og_require_dependencies()

add_library(omega_atmosphere STATIC)
og_register(omega_atmosphere)
target_include_directories(omega_atmosphere PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)
target_sources(omega_atmosphere PRIVATE
    src/atmosphere/atmosphere_serializer.cpp
    src/atmosphere_runtime.cpp
    src/features/environment/atmosphere_selection.cpp
    src/features/environment/atmosphere_sky_feature.cpp
    src/features/environment/environment_map_gen.cpp
)
target_link_libraries(omega_atmosphere PUBLIC
    omega_graphics::omega_graphics
    omega_lights::omega_lights
)
find_package(glm CONFIG REQUIRED)
target_link_libraries(omega_atmosphere PRIVATE glm::glm)

include(GNUInstallDirs)
include(cmake/Shaders.cmake)
get_target_property(_lights omega_lights::omega_lights OG_SHADER_SOURCE_DIR)
get_target_property(_cubemap omega_cubemap::omega_cubemap OG_SHADER_SOURCE_DIR)
og_compile_shaders(omega_atmosphere BACKEND VULKAN INCLUDE_DIRS "${_lights}" "${_cubemap}")
get_target_property(_shader_output omega_atmosphere OG_SHADER_OUTPUT_DIR)
install(DIRECTORY "${_shader_output}/" DESTINATION "${CMAKE_INSTALL_DATADIR}/omega_atmosphere/shaders/$<CONFIG>" FILES_MATCHING PATTERN "*.spv")
install(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/assets/shaders/" DESTINATION "${CMAKE_INSTALL_DATADIR}/omega_atmosphere/shader-source")


og_install_library(omega_atmosphere)
og_add_optional_targets()
