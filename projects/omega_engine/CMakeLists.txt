cmake_minimum_required(VERSION 3.25)
include("${CMAKE_CURRENT_LIST_DIR}/cmake/Module.cmake")
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR AND (OMEGA_ENGINE_BUILD_TESTS OR OGRAPHICS_BUILD_TESTS))
    list(APPEND VCPKG_MANIFEST_FEATURES examples)
endif()
og_prepare("${CMAKE_CURRENT_SOURCE_DIR}")
project(omega_engine VERSION "${OG_MODULE_VERSION}" LANGUAGES CXX)
og_require_option(OMEGA_ENGINE_GRAPHICS_BACKEND VULKAN)
og_require_option(OMEGA_ENGINE_PLATFORM_BACKEND GLFW)
og_require_option(OGFX_BACKEND "${OMEGA_ENGINE_GRAPHICS_BACKEND}")
og_require_option(OPLATFORM_BACKEND "${OMEGA_ENGINE_PLATFORM_BACKEND}")
og_require_option(OPLATFORM_GRAPHICS_BACKEND "${OMEGA_ENGINE_GRAPHICS_BACKEND}")
og_require_option(OMEGA_CLIP_DEPTH_ZERO_TO_ONE 1)
og_require_option(OMEGA_PROJECTION_FLIP_Y 1)
og_require_option(OMEGA_PROJECTION_LEFT_HANDED 0)

og_require_dependencies()
og_check_target_option(ogfx::ogfx OG_BACKEND "${OMEGA_ENGINE_GRAPHICS_BACKEND}")
og_check_target_option(oplatform::oplatform OG_PLATFORM_BACKEND "${OMEGA_ENGINE_PLATFORM_BACKEND}")
og_check_target_option(oplatform::oplatform OG_BACKEND "${OMEGA_ENGINE_GRAPHICS_BACKEND}")
og_check_target_option(omega_engine_core::omega_engine_core OG_CLIP_DEPTH "${OMEGA_CLIP_DEPTH_ZERO_TO_ONE}")
og_check_target_option(omega_engine_core::omega_engine_core OG_FLIP_Y "${OMEGA_PROJECTION_FLIP_Y}")
og_check_target_option(omega_engine_core::omega_engine_core OG_LEFT_HANDED "${OMEGA_PROJECTION_LEFT_HANDED}")

add_library(omega_engine STATIC)

og_register(omega_engine)

target_compile_features(
    omega_engine
    PUBLIC
        cxx_std_20
)

target_include_directories(
    omega_engine
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

target_sources(
    omega_engine
    PRIVATE
        src/engine/engine.cpp
        src/engine/runtime_module.cpp

        src/project/assets/project_asset_system.cpp

        src/component_serializer/register_component_serializers.cpp

        src/platform/platform_system.cpp

 "tests/geometry_tests.cpp")

find_package(Threads REQUIRED)
find_package(nlohmann_json CONFIG REQUIRED)

target_link_libraries(
    omega_engine
    PUBLIC
        oplatform::oplatform
        ogfx::ogfx
        orendergraph::orendergraph
        orenderer::orenderer
        omega_engine_core::omega_engine_core
        omega_ecs::omega_ecs
        omega_serialization::omega_serialization
        omega_scene::omega_scene
        omega_graphics::omega_graphics
        omega_project::omega_project
        omega_assets::omega_assets
        nlohmann_json::nlohmann_json

    PRIVATE
        Threads::Threads
)

target_precompile_headers(
    omega_engine
    PRIVATE
        <cstdint>
        <vector>
        <array>
        <memory>
        <string>
        <unordered_map>
        <unordered_set>
        <functional>
        <optional>
        <algorithm>
        <cmath>
        <utility>
        <type_traits>
        <mutex>
)

find_package(glm CONFIG REQUIRED)
target_link_libraries(omega_engine PRIVATE glm::glm)

set_target_properties(omega_engine PROPERTIES OG_BACKEND "${OMEGA_ENGINE_GRAPHICS_BACKEND}" OG_PLATFORM_BACKEND "${OMEGA_ENGINE_PLATFORM_BACKEND}")

og_install_library(omega_engine)

og_add_optional_targets()
