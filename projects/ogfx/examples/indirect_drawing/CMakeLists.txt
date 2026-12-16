add_executable(indirect_drawing)

target_sources(
    indirect_drawing
    PRIVATE
        main.cpp
 )

target_link_libraries(
    indirect_drawing
    PRIVATE
        oplatform::oplatform
        ogfx::ogfx
)

ogfx_compile_shaders(
    indirect_drawing
)