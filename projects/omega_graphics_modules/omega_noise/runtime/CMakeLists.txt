cmake_minimum_required(VERSION 3.25)
include("${CMAKE_CURRENT_LIST_DIR}/cmake/Module.cmake")
og_prepare("${CMAKE_CURRENT_SOURCE_DIR}")
project(omega_noise VERSION "${OG_MODULE_VERSION}" LANGUAGES CXX)

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)
add_library(omega_noise INTERFACE)
add_library(omega_noise::omega_noise ALIAS omega_noise)
add_library(ographics::omega_noise ALIAS omega_noise)
set_target_properties(omega_noise PROPERTIES
    OG_MODULE_VERSION "${PROJECT_VERSION}"
    OG_SHADER_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/assets/shaders")

set(_package "${CMAKE_INSTALL_LIBDIR}/cmake/omega_noise")
install(DIRECTORY assets/shaders/ DESTINATION "${CMAKE_INSTALL_DATADIR}/omega_noise/shader-source")
install(TARGETS omega_noise EXPORT omega_noiseTargets)
install(EXPORT omega_noiseTargets NAMESPACE omega_noise:: DESTINATION "${_package}")
configure_package_config_file(cmake/omega_noiseConfig.cmake.in
    "${CMAKE_CURRENT_BINARY_DIR}/omega_noiseConfig.cmake" INSTALL_DESTINATION "${_package}")
write_basic_package_version_file("${CMAKE_CURRENT_BINARY_DIR}/omega_noiseConfigVersion.cmake"
    VERSION "${PROJECT_VERSION}" COMPATIBILITY ExactVersion)
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/omega_noiseConfig.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/omega_noiseConfigVersion.cmake" DESTINATION "${_package}")
