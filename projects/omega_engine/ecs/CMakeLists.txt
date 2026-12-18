cmake_minimum_required(VERSION 3.25)
include("${CMAKE_CURRENT_LIST_DIR}/cmake/Module.cmake")
og_prepare("${CMAKE_CURRENT_SOURCE_DIR}")
project(omega_ecs VERSION "${OG_MODULE_VERSION}" LANGUAGES CXX)

og_require_dependencies()

add_library(omega_ecs STATIC)
og_register(omega_ecs)
target_compile_features(omega_ecs PUBLIC cxx_std_20)

target_include_directories(omega_ecs PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)

target_sources(omega_ecs PRIVATE
    src/entity/entity_iterator.cpp
    src/entity/entity_system.cpp
    src/hierarchy/hierarchy_system.cpp
    src/component/component_dependency_graph.cpp
    src/component/component_system.cpp
)

target_link_libraries(omega_ecs PUBLIC omega_engine_core::omega_engine_core)

og_install_library(omega_ecs)
og_add_optional_targets()
