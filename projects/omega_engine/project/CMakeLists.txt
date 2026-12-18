cmake_minimum_required(VERSION 3.25)
include("${CMAKE_CURRENT_LIST_DIR}/cmake/Module.cmake")
og_prepare("${CMAKE_CURRENT_SOURCE_DIR}")
project(omega_project VERSION "${OG_MODULE_VERSION}" LANGUAGES CXX)

og_require_dependencies()

add_library(omega_project STATIC)
og_register(omega_project)

target_include_directories(omega_project PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)

target_sources(omega_project PRIVATE
    src/project.cpp
    src/project_serializer.cpp
    src/project_system.cpp
    src/project_validation.cpp
)

find_package(nlohmann_json CONFIG REQUIRED)
target_link_libraries(omega_project
    PUBLIC omega_engine_core::omega_engine_core
    PRIVATE nlohmann_json::nlohmann_json
)

og_install_library(omega_project)
og_add_optional_targets()
