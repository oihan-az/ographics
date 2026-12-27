include("${CMAKE_CURRENT_LIST_DIR}/../cmake/Shaders.cmake")
og_require_example_dependencies()

add_executable(omega_egine_demo)

target_compile_definitions(
    omega_egine_demo 
    PRIVATE
        OMEGA_ASSET_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets"
)

target_sources(
    omega_egine_demo
    PRIVATE
        main.cpp
 )

target_link_libraries(
    omega_egine_demo
    PRIVATE
        oplatform::oplatform
        ogfx::ogfx
        orendergraph::orendergraph
        orenderer::orenderer
        omega_engine_core::omega_engine_core
        omega_engine::omega_engine
        omega_pbr::omega_pbr
)

ogfx_compile_shaders(
    omega_egine_demo
)
og_stage_module_shaders(omega_egine_demo omega_shadows)
og_stage_module_shaders(omega_egine_demo omega_atmosphere)
og_stage_module_shaders(omega_egine_demo omega_ibl)
og_stage_module_shaders(omega_egine_demo omega_volumetric_fog)
og_stage_module_shaders(omega_egine_demo omega_tone_mapping)
og_stage_module_shaders(omega_egine_demo omega_pbr_surface)
og_stage_module_shaders(omega_egine_demo omega_skybox)
