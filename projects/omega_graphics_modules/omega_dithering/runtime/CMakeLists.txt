cmake_minimum_required(VERSION 3.25)
include("${CMAKE_CURRENT_LIST_DIR}/cmake/Module.cmake")
og_prepare("${CMAKE_CURRENT_SOURCE_DIR}")
project(omega_dithering VERSION "${OG_MODULE_VERSION}" LANGUAGES CXX)

og_require_dependencies()

add_library(omega_dithering STATIC)
og_register(omega_dithering)
target_include_directories(omega_dithering PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)
target_sources(omega_dithering PRIVATE
    src/features/post_processing/dithering_feature.cpp
    src/dithering_runtime.cpp
)
target_link_libraries(omega_dithering PUBLIC
    omega_graphics::omega_graphics
)

include(GNUInstallDirs)
include(cmake/Shaders.cmake)
get_target_property(_noise omega_noise::omega_noise OG_SHADER_SOURCE_DIR)
og_compile_shaders(omega_dithering BACKEND VULKAN INCLUDE_DIRS "${_noise}")
get_target_property(_shader_output omega_dithering OG_SHADER_OUTPUT_DIR)
install(DIRECTORY "${_shader_output}/" DESTINATION "${CMAKE_INSTALL_DATADIR}/omega_dithering/shaders/$<CONFIG>" FILES_MATCHING PATTERN "*.spv")
install(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/assets/shaders/" DESTINATION "${CMAKE_INSTALL_DATADIR}/omega_dithering/shader-source")


og_install_library(omega_dithering)
og_add_optional_targets()
