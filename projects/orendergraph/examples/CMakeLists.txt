include("${CMAKE_CURRENT_LIST_DIR}/../cmake/Shaders.cmake")
og_require_example_dependencies()

add_subdirectory("quad_compute")
add_subdirectory("ray_tracing_triangles")
