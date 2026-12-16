cmake_minimum_required(VERSION 3.25)
include("${CMAKE_CURRENT_LIST_DIR}/cmake/Module.cmake")
og_prepare("${CMAKE_CURRENT_SOURCE_DIR}")
project(ogfx VERSION "${OG_MODULE_VERSION}" LANGUAGES CXX)
og_require_option(OGFX_BACKEND VULKAN)

og_require_dependencies()

add_library(ogfx STATIC)

og_register(ogfx)

target_compile_features(
    ogfx
    PUBLIC
        cxx_std_20
)

target_include_directories(
    ogfx
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>

    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_compile_definitions(
    ogfx
    PRIVATE
        OGFX_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}"
)

option(OGFX_ENABLE_LOGS "Enable logging for ogfx" ON)

if(OGFX_ENABLE_LOGS)
    message(STATUS "ogfx: Logging ENABLED")

    target_compile_definitions(
        ogfx
        PRIVATE
            OGFX_ENABLE_LOGS
    )
else()
    message(STATUS "ogfx: Logging DISABLED")
endif()

target_sources(
    ogfx
    PRIVATE
        src/debug.cpp
        
)

if(OGFX_BACKEND STREQUAL "VULKAN")

    add_subdirectory(src/backends/vulkan)

else()

    message(FATAL_ERROR "Unsupported OGFX_BACKEND : ${OGFX_BACKEND }")

endif()
find_package(magic_enum CONFIG REQUIRED)
target_link_libraries(ogfx PUBLIC magic_enum::magic_enum)

set_target_properties(ogfx PROPERTIES OG_BACKEND "${OGFX_BACKEND}")

og_install_library(ogfx)

og_add_optional_targets()
