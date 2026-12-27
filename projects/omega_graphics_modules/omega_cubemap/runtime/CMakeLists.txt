cmake_minimum_required(VERSION 3.25)
include("${CMAKE_CURRENT_LIST_DIR}/cmake/Module.cmake")
og_prepare("${CMAKE_CURRENT_SOURCE_DIR}")
project(omega_cubemap VERSION "${OG_MODULE_VERSION}" LANGUAGES CXX)

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)
add_library(omega_cubemap INTERFACE)
add_library(omega_cubemap::omega_cubemap ALIAS omega_cubemap)
add_library(ographics::omega_cubemap ALIAS omega_cubemap)
set_target_properties(omega_cubemap PROPERTIES
    OG_MODULE_VERSION "${PROJECT_VERSION}"
    OG_SHADER_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/assets/shaders")

set(_package "${CMAKE_INSTALL_LIBDIR}/cmake/omega_cubemap")
install(DIRECTORY assets/shaders/ DESTINATION "${CMAKE_INSTALL_DATADIR}/omega_cubemap/shader-source")
install(TARGETS omega_cubemap EXPORT omega_cubemapTargets)
install(EXPORT omega_cubemapTargets NAMESPACE omega_cubemap:: DESTINATION "${_package}")
configure_package_config_file(cmake/omega_cubemapConfig.cmake.in
    "${CMAKE_CURRENT_BINARY_DIR}/omega_cubemapConfig.cmake" INSTALL_DESTINATION "${_package}")
write_basic_package_version_file("${CMAKE_CURRENT_BINARY_DIR}/omega_cubemapConfigVersion.cmake"
    VERSION "${PROJECT_VERSION}" COMPATIBILITY ExactVersion)
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/omega_cubemapConfig.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/omega_cubemapConfigVersion.cmake" DESTINATION "${_package}")
