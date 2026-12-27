cmake_minimum_required(VERSION 3.25)
include("${CMAKE_CURRENT_LIST_DIR}/cmake/Module.cmake")
og_prepare("${CMAKE_CURRENT_SOURCE_DIR}")
project(omega_skybox VERSION "${OG_MODULE_VERSION}" LANGUAGES CXX)

og_require_dependencies()

add_library(omega_skybox STATIC)
og_register(omega_skybox)
target_include_directories(omega_skybox PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)
target_sources(omega_skybox PRIVATE src/skybox_feature.cpp)
target_link_libraries(omega_skybox PUBLIC
    omega_graphics::omega_graphics
)

include(cmake/Shaders.cmake)
og_compile_shaders(omega_skybox BACKEND VULKAN)
include(GNUInstallDirs)
get_target_property(_shader_output omega_skybox OG_SHADER_OUTPUT_DIR)
install(DIRECTORY "${_shader_output}/" DESTINATION "${CMAKE_INSTALL_DATADIR}/omega_skybox/shaders/$<CONFIG>" FILES_MATCHING PATTERN "*.spv")
install(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/assets/shaders/" DESTINATION "${CMAKE_INSTALL_DATADIR}/omega_skybox/shader-source")

get_target_property(OG_SHADER_RELATIVE_FILES omega_skybox OG_SHADER_RELATIVE_FILES)
og_install_library(omega_skybox)
og_add_optional_targets()
