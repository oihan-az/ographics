cmake_minimum_required(VERSION 3.25)
include("${CMAKE_CURRENT_LIST_DIR}/cmake/Module.cmake")
og_prepare("${CMAKE_CURRENT_SOURCE_DIR}")
project(omega_serialization VERSION "${OG_MODULE_VERSION}" LANGUAGES CXX)

og_require_dependencies()

add_library(omega_serialization STATIC)
og_register(omega_serialization)
target_compile_features(omega_serialization PUBLIC cxx_std_20)

target_include_directories(omega_serialization PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)

target_sources(omega_serialization PRIVATE
    src/asset/asset_serialization_registry.cpp
    src/asset/persistent_asset_registry.cpp
    src/entity_hierarchy/entity_hierarchy_serializer.cpp
)

find_package(nlohmann_json CONFIG REQUIRED)
target_link_libraries(omega_serialization PUBLIC
    omega_engine_core::omega_engine_core
    omega_ecs::omega_ecs
    nlohmann_json::nlohmann_json
)

og_install_library(omega_serialization)
og_add_optional_targets()
