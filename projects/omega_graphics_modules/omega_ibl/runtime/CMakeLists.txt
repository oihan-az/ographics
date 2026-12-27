cmake_minimum_required(VERSION 3.25)
include("${CMAKE_CURRENT_LIST_DIR}/cmake/Module.cmake")
og_prepare("${CMAKE_CURRENT_SOURCE_DIR}")
project(omega_ibl VERSION "${OG_MODULE_VERSION}" LANGUAGES CXX)

og_require_dependencies()

add_library(omega_ibl STATIC)
og_register(omega_ibl)
target_include_directories(omega_ibl PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)
target_sources(omega_ibl PRIVATE
    src/features/environment/brdf_lut_gen.cpp
    src/features/environment/environment_prefilter_feature.cpp
    src/features/environment/irradiance_map_gen.cpp
    src/ibl/ibl_runtime.cpp
    src/settings_io.cpp
)
target_link_libraries(omega_ibl PUBLIC
    omega_graphics::omega_graphics
)
find_package(glm CONFIG REQUIRED)
target_link_libraries(omega_ibl PRIVATE glm::glm)

include(GNUInstallDirs)
include(cmake/Shaders.cmake)
get_target_property(_graphics omega_graphics::omega_graphics OG_SHADER_SOURCE_DIR)
og_compile_shaders(omega_ibl BACKEND VULKAN INCLUDE_DIRS "${_graphics}")
get_target_property(_shader_output omega_ibl OG_SHADER_OUTPUT_DIR)
install(DIRECTORY "${_shader_output}/" DESTINATION "${CMAKE_INSTALL_DATADIR}/omega_ibl/shaders/$<CONFIG>" FILES_MATCHING PATTERN "*.spv")
install(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/assets/shaders/" DESTINATION "${CMAKE_INSTALL_DATADIR}/omega_ibl/shader-source")


og_install_library(omega_ibl)
og_add_optional_targets()
