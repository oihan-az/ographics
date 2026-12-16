add_executable(ray_tracing_triangles)

target_sources(
    ray_tracing_triangles
    PRIVATE
        main.cpp
 )

target_link_libraries(
    ray_tracing_triangles
    PRIVATE
        oplatform::oplatform
        ogfx::ogfx
)

ogfx_compile_shaders(
    ray_tracing_triangles
)