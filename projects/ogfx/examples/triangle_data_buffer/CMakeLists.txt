add_executable(triangle_data_buffer)

target_sources(
    triangle_data_buffer
    PRIVATE
        main.cpp
 )

target_link_libraries(
    triangle_data_buffer
    PRIVATE
        oplatform::oplatform
        ogfx::ogfx
)

ogfx_compile_shaders(
    triangle_data_buffer
)