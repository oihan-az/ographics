add_executable(quad_compute)

target_sources(
    quad_compute
    PRIVATE
        main.cpp
 )

target_link_libraries(
    quad_compute
    PRIVATE
        oplatform::oplatform
        ogfx::ogfx
)

ogfx_compile_shaders(
    quad_compute
)