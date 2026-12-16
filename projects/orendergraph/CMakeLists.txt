cmake_minimum_required(VERSION 3.25)
include("${CMAKE_CURRENT_LIST_DIR}/cmake/Module.cmake")
og_prepare("${CMAKE_CURRENT_SOURCE_DIR}")
project(orendergraph VERSION "${OG_MODULE_VERSION}" LANGUAGES CXX)

og_require_dependencies()

add_library(orendergraph STATIC)

og_register(orendergraph)

target_compile_features(
    orendergraph
    PUBLIC
        cxx_std_20
)

target_include_directories(
    orendergraph
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>

    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_compile_definitions(
    orendergraph
    PRIVATE
        orendergraph_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}"
)

target_sources(
    orendergraph
    PRIVATE
        src/render_graph.cpp
        src/render_graph_profiler.cpp
        src/resource_pool_registry.cpp
        src/object_cache.cpp
        src/node_context/resource_set_context.cpp
        src/node_context/pipeline_context.cpp
        src/node_context/raster_context.cpp
        src/node_context/compute_context.cpp
        src/node_context/ray_tracing_context.cpp
        src/node_context/blas_context.cpp
        src/node_context/tlas_context.cpp
        src/node_context/blit_context.cpp
)

target_link_libraries(
    orendergraph
    PUBLIC
        ogfx::ogfx
)

target_precompile_headers(
    orendergraph
    PRIVATE
        <cstdint>
        <vector>
        <memory>
        <string>
        <unordered_map>
        <unordered_set>
        <functional>
        <optional>
        <type_traits>
        <algorithm>
)
og_install_library(orendergraph)

og_add_optional_targets()
