add_executable(quad_textured)

target_sources(
    quad_textured
    PRIVATE
        main.cpp
 )

target_link_libraries(
    quad_textured
    PRIVATE
        oplatform::oplatform
        ogfx::ogfx
)

ogfx_compile_shaders(
    quad_textured
)