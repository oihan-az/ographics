add_executable(quad_inline_constants)

target_sources(
    quad_inline_constants
    PRIVATE
        main.cpp
 )

target_link_libraries(
    quad_inline_constants
    PRIVATE
        oplatform::oplatform
        ogfx::ogfx
)

ogfx_compile_shaders(
    quad_inline_constants
)