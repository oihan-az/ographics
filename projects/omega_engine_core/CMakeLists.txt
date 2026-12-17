cmake_minimum_required(VERSION 3.25)
include("${CMAKE_CURRENT_LIST_DIR}/cmake/Module.cmake")
og_prepare("${CMAKE_CURRENT_SOURCE_DIR}")
project(omega_engine_core VERSION "${OG_MODULE_VERSION}" LANGUAGES CXX)
set(OMEGA_CLIP_DEPTH_ZERO_TO_ONE 1 CACHE STRING "Clip depth uses zero to one")
set(OMEGA_PROJECTION_FLIP_Y 1 CACHE STRING "Flip projection Y")
set(OMEGA_PROJECTION_LEFT_HANDED 0 CACHE STRING "Left handed projection")
foreach(_flag IN ITEMS OMEGA_CLIP_DEPTH_ZERO_TO_ONE OMEGA_PROJECTION_FLIP_Y OMEGA_PROJECTION_LEFT_HANDED)
    if(NOT "${${_flag}}" MATCHES "^[01]$")
        message(FATAL_ERROR "${_flag} must be 0 or 1")
    endif()
endforeach()

og_require_dependencies()

add_library(omega_engine_core STATIC)

og_register(omega_engine_core)

target_compile_features(
    omega_engine_core
    PUBLIC
        cxx_std_20
)

target_include_directories(
    omega_engine_core
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>

    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_compile_definitions(
    omega_engine_core
    PRIVATE
        omega_engine_core_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}"
    PUBLIC
        OMEGA_PROJECTION_FLIP_Y=${OMEGA_PROJECTION_FLIP_Y}
        OMEGA_CLIP_DEPTH_ZERO_TO_ONE=${OMEGA_CLIP_DEPTH_ZERO_TO_ONE}
        OMEGA_PROJECTION_LEFT_HANDED=${OMEGA_PROJECTION_LEFT_HANDED}
)

target_sources(
    omega_engine_core
    PRIVATE
        "src/math/quaternion.cpp"
        "src/math/matrix_transform.cpp"
        "src/math/matrix_projection.cpp"
        "src/math/matrix4.cpp"
        "src/math/vector2.cpp"
        "src/math/vector3.cpp"
        "src/math/vector4.cpp"

        "src/event/event_system.cpp"

        "src/entity/entity_iterator.cpp"
        "src/entity/entity_system.cpp"

        "src/hierarchy/hierarchy_system.cpp"

        "src/component/component_dependency_graph.cpp"
        "src/component/component_system.cpp"

        "src/memory/range_allocator.cpp"

        "src/filesystem/path.cpp"
        "src/filesystem/file_io.cpp"
        "src/filesystem/temporary_directory.cpp"
        "src/filesystem/atomic_file_writer.cpp"

        "src/uuid.cpp"

        "src/performance/performance_system.cpp"
        "src/performance/process_memory_info.cpp"
        "src/performance/memory_monitor.cpp"

        "src/name/entity_name.cpp" 

        "src/loading/loading_context.cpp"
        "src/loading/loading_executor.cpp"
)

find_package(glm CONFIG REQUIRED)
target_link_libraries(omega_engine_core PUBLIC glm::glm)

if(WIN32)
    target_compile_definitions(omega_engine_core PRIVATE PSAPI_VERSION=1)
    target_link_libraries(omega_engine_core PRIVATE Psapi)
endif()
find_package(Threads REQUIRED)
target_link_libraries(omega_engine_core PUBLIC Threads::Threads)

set_target_properties(omega_engine_core PROPERTIES OG_CLIP_DEPTH "${OMEGA_CLIP_DEPTH_ZERO_TO_ONE}" OG_FLIP_Y "${OMEGA_PROJECTION_FLIP_Y}" OG_LEFT_HANDED "${OMEGA_PROJECTION_LEFT_HANDED}")

og_install_library(omega_engine_core)

og_add_optional_targets()
