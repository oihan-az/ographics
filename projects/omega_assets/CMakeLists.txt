cmake_minimum_required(VERSION 3.25)
include("${CMAKE_CURRENT_LIST_DIR}/cmake/Module.cmake")
og_prepare("${CMAKE_CURRENT_SOURCE_DIR}")
project(omega_assets VERSION "${OG_MODULE_VERSION}" LANGUAGES CXX)

og_require_dependencies()

add_library(omega_assets INTERFACE)
add_library(omega_assets::omega_assets ALIAS omega_assets)
add_library(ographics::omega_assets ALIAS omega_assets)
set_target_properties(omega_assets PROPERTIES OG_MODULE_VERSION "${PROJECT_VERSION}")
target_compile_features(omega_assets INTERFACE cxx_std_20)

target_include_directories(omega_assets INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)

target_link_libraries(omega_assets INTERFACE omega_engine_core::omega_engine_core)

og_install_library(omega_assets)
og_add_optional_targets()
