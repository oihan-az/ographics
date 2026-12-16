add_library(omega_engine_core STATIC)

add_library(ographics::omega_engine_core ALIAS omega_engine_core)

target_compile_features(
    omega_engine_core
    PUBLIC
        cxx_std_20
)

target_include_directories(
    omega_engine_core
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include

    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_compile_definitions(
    omega_engine_core
    PRIVATE
        omega_engine_core_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}"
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