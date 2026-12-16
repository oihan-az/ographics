add_executable(orendergraph_ray_tracing_triangles)

target_sources(
    orendergraph_ray_tracing_triangles
    PRIVATE
        main.cpp
 )

target_link_libraries(
    orendergraph_ray_tracing_triangles
    PRIVATE
        oplatform::oplatform
        ogfx::ogfx
        orendergraph::orendergraph
)

ogfx_compile_shaders(
    orendergraph_ray_tracing_triangles
)