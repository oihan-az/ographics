cmake_minimum_required(VERSION 3.25)
include("${CMAKE_CURRENT_LIST_DIR}/cmake/Module.cmake")
og_prepare("${CMAKE_CURRENT_SOURCE_DIR}")
project(omega_scene VERSION "${OG_MODULE_VERSION}" LANGUAGES CXX)

og_require_dependencies()

add_library(omega_scene STATIC)
og_register(omega_scene)
target_compile_features(omega_scene PUBLIC cxx_std_20)

target_include_directories(omega_scene PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)

target_sources(omega_scene PRIVATE
    src/name/entity_name.cpp
    src/name/name_serializer.cpp
    src/prefab/prefab_asset_persistence.cpp
    src/prefab/prefab_connection.cpp
    src/prefab/prefab_system.cpp
    src/scene/scene.cpp
    src/scene/scene_serializer.cpp
    src/transform/matrix_transform.cpp
    src/transform/transform_serializer.cpp
    src/transform/transform_system.cpp
)

target_link_libraries(omega_scene PUBLIC
    omega_engine_core::omega_engine_core
    omega_ecs::omega_ecs
    omega_assets::omega_assets
    omega_serialization::omega_serialization
)

og_install_library(omega_scene)
og_add_optional_targets()
