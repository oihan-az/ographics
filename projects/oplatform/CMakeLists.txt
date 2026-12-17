cmake_minimum_required(VERSION 3.25)
include("${CMAKE_CURRENT_LIST_DIR}/cmake/Module.cmake")
og_prepare("${CMAKE_CURRENT_SOURCE_DIR}")
project(oplatform VERSION "${OG_MODULE_VERSION}" LANGUAGES CXX)
og_require_option(OPLATFORM_BACKEND GLFW)
og_require_option(OPLATFORM_GRAPHICS_BACKEND VULKAN)
og_require_option(OGFX_BACKEND "${OPLATFORM_GRAPHICS_BACKEND}")

og_require_dependencies()
og_check_target_option(ogfx::ogfx OG_BACKEND "${OPLATFORM_GRAPHICS_BACKEND}")

add_library(oplatform STATIC)

og_register(oplatform)

target_compile_features(
    oplatform
    PUBLIC
        cxx_std_20
)

target_include_directories(
    oplatform
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>

    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_compile_definitions(
    oplatform
    PRIVATE
        OPLATFORM_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}"
)

option(OPLATFORM_ENABLE_LOGS "Enable logging for oplatform" ON)

if(OPLATFORM_ENABLE_LOGS)
    message(STATUS "oplatform: Logging ENABLED")

    target_compile_definitions(
        oplatform
        PRIVATE
            OPLATFORM_ENABLE_LOGS
    )
else()
    message(STATUS "oplatform: Logging DISABLED")
endif()

target_sources(
    oplatform
    PRIVATE
        "src/debug.cpp"
        "src/user_directories.cpp"
        "src/backends/glfw/glfw_runtime.cpp"
        "src/backends/glfw/glfw_window.cpp"
        "src/backends/glfw/glfw_access.cpp"
        "src/backends/glfw/glfw_file_drop_source.cpp")

find_package(glfw3 CONFIG REQUIRED)

target_link_libraries(
    oplatform
    PUBLIC
        glfw
)

target_link_libraries(
    oplatform
    PUBLIC
        ogfx::ogfx
)

if(OPLATFORM_GRAPHICS_BACKEND  STREQUAL "VULKAN")

    add_subdirectory(src/backends/glfw/backends/vulkan)

else()

    message(FATAL_ERROR "Unsupported OPLATFORM_GRAPHICS_BACKEND: ${OPLATFORM_GRAPHICS_BACKEND}")

endif()

if(WIN32)

    target_sources(
        oplatform
        PRIVATE
            src/backends/glfw/backends/win32/window_chrome.cpp
            src/backends/glfw/backends/win32/file_dialog.cpp
    )

    target_link_libraries(
        oplatform
        PRIVATE
            comctl32
            user32
            dwmapi
            ole32
            shell32
            uuid
    )

else()
    target_sources(oplatform PRIVATE src/backends/glfw/file_dialog.cpp)
endif()
set_target_properties(oplatform PROPERTIES OG_BACKEND "${OPLATFORM_GRAPHICS_BACKEND}" OG_PLATFORM_BACKEND "${OPLATFORM_BACKEND}")

og_install_library(oplatform)

og_add_optional_targets()
