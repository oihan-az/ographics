add_executable(orendergraph_quad_compute)

target_sources(
    orendergraph_quad_compute
    PRIVATE
        main.cpp
 )

target_link_libraries(
    orendergraph_quad_compute
    PRIVATE
        oplatform::oplatform
        ogfx::ogfx
        orendergraph::orendergraph
)

ogfx_compile_shaders(
    orendergraph_quad_compute
)