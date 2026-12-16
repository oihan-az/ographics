add_executable(ray_tracing_sphere)

target_sources(
    ray_tracing_sphere
    PRIVATE
        main.cpp
 )

target_link_libraries(
    ray_tracing_sphere
    PRIVATE
        oplatform::oplatform
        ogfx::ogfx
)

ogfx_compile_shaders(
    ray_tracing_sphere
)