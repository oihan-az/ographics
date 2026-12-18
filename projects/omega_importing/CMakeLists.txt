cmake_minimum_required(VERSION 3.25)
include("${CMAKE_CURRENT_LIST_DIR}/cmake/Module.cmake")
og_prepare("${CMAKE_CURRENT_SOURCE_DIR}")
project(omega_importing VERSION "${OG_MODULE_VERSION}" LANGUAGES CXX)

og_require_dependencies()

add_library(omega_importing STATIC)
og_register(omega_importing)
target_compile_features(omega_importing PUBLIC cxx_std_20)

target_include_directories(omega_importing PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)

target_sources(omega_importing PRIVATE
    src/asset_file_importer.cpp
    src/register_asset_file_importers.cpp
    src/assimp/assimp_scene_reader.cpp
    src/assimp/assimp_texture_reader.cpp
    src/assimp/materials/opaque_material_reader.cpp
    src/assimp/materials/pbr_opaque_material_reader.cpp
    src/stb/stb_texture_reader.cpp
    src/texture/texture_builder.cpp
    src/importers/mesh_file_importer.cpp
    src/importers/texture_file_importer.cpp
    src/importers/prefab_file_importer.cpp
    src/prefab_import_builder.cpp
    src/model/prefab_importer.cpp
    src/model/model_import_context.cpp
    src/model/model_material_import_registry.cpp
    src/model/model_primitive_registry.cpp
    src/model/materials/opaque_model_material.cpp
    src/model/materials/pbr_opaque_model_material.cpp
)

find_package(assimp CONFIG REQUIRED)
find_package(Stb REQUIRED)
target_include_directories(omega_importing PRIVATE ${Stb_INCLUDE_DIR} ${Stb_INCLUDE_DIRS})
target_link_libraries(omega_importing PUBLIC
    omega_engine::omega_engine
    omega_ecs::omega_ecs
    omega_serialization::omega_serialization
    omega_scene::omega_scene
    omega_graphics::omega_graphics
    omega_pbr::omega_pbr
    assimp::assimp
)

og_install_library(omega_importing)
og_add_optional_targets()
