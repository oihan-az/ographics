add_executable(cubemap)

target_sources(
    cubemap
    PRIVATE
        main.cpp
 )

target_link_libraries(
    cubemap
    PRIVATE
        oplatform::oplatform
        ogfx::ogfx
)

ogfx_compile_shaders(
    cubemap
)