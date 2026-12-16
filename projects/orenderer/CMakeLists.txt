cmake_minimum_required(VERSION 3.25)
include("${CMAKE_CURRENT_LIST_DIR}/cmake/Module.cmake")
og_prepare("${CMAKE_CURRENT_SOURCE_DIR}")
project(orenderer VERSION "${OG_MODULE_VERSION}" LANGUAGES CXX)

og_require_dependencies()

add_library(orenderer STATIC)

og_register(orenderer)

target_compile_features(
    orenderer
    PUBLIC
        cxx_std_20
)

target_include_directories(
    orenderer
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>

    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_compile_definitions(
    orenderer
    PRIVATE
        orenderer_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}"
)

target_sources(
    orenderer
    PRIVATE
        src/renderer.cpp
        src/render_pipeline.cpp
        src/render_feature_context.cpp

)

target_link_libraries(
    orenderer
    PUBLIC
        ogfx::ogfx
        orendergraph::orendergraph
)
og_install_library(orenderer)

og_add_optional_targets()
