add_library(omega_engine STATIC)

target_compile_features(
    omega_engine
    PUBLIC
        cxx_std_20
)

target_include_directories(
    omega_engine
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_sources(
    omega_engine
    PRIVATE
        src/engine/engine.cpp

        src/platform/platform_system.cpp

        src/transform/matrix_transform.cpp
        src/transform/transform_system.cpp

        src/camera/matrix_camera.cpp
        src/camera/camera_system.cpp

        src/frustum/frustum.cpp

        src/mesh/mesh_asset.cpp
        src/mesh/vertex.cpp
        src/mesh/mesh_primitives.cpp

        src/texture/texture_asset.cpp


        src/graphics/assets/graphics_asset_system.cpp
        src/graphics/assets/graphics_asset_usage_system.cpp
        src/graphics/assets/lifetime/gpu_submission_tracker.cpp
        src/graphics/assets/loading/processed_asset_store.cpp
        src/graphics/assets/assets/material/material_binding_cache.cpp
        src/graphics/assets/assets/mesh/mesh_backend.cpp
        src/graphics/assets/assets/mesh/mesh_metadata.cpp
        src/graphics/assets/assets/texture/gpu_texture_representation.cpp
        src/graphics/assets/assets/texture/texture_backend.cpp
        src/graphics/assets/assets/texture/texture_metadata.cpp
        src/graphics/assets/upload/gpu_upload_manager.cpp

        src/graphics/graphics_system.cpp

        src/renderable/register_renderables.cpp

        src/graphics/pipelines/raster_pipeline/raster_pipeline.cpp
        src/graphics/pipelines/raster_pipeline/features/pbr_opaque_feature.cpp
        src/graphics/pipelines/raster_pipeline/features/to_swapchain_feature.cpp
        src/graphics/pipelines/raster_pipeline/features/environment_map_gen.cpp
        src/graphics/pipelines/raster_pipeline/features/skybox_feature.cpp
        src/graphics/pipelines/raster_pipeline/features/dithering_feature.cpp
        src/graphics/pipelines/raster_pipeline/features/environment_prefilter_feature.cpp
        src/graphics/pipelines/raster_pipeline/features/brdf_lut_gen.cpp
        src/graphics/pipelines/raster_pipeline/features/irradiance_map_gen.cpp
        src/graphics/pipelines/raster_pipeline/features/tone_mapping_feature.cpp
        src/graphics/pipelines/raster_pipeline/features/auto_exposure_feature.cpp
        src/graphics/pipelines/raster_pipeline/features/shadow_map_gen.cpp
        src/graphics/pipelines/raster_pipeline/features/light_data_feature.cpp
        src/graphics/pipelines/raster_pipeline/features/shadow_data_feature.cpp
        src/graphics/pipelines/raster_pipeline/features/volumetric_fog_feature.cpp

        src/graphics/resources/gpu_dynamic_buffer.cpp

        src/graphics/performance/gpu_memory_monitor.cpp

        src/loader/loader.cpp
        "src/assets/assimp/assimp_importer.cpp"
        src/assets/texture_loader.cpp

        src/model/model_system.cpp

        src/shadows/shadow_cascades.cpp
        src/shadows/shadow_lod.cpp
        src/shadows/atlas/shadow_atlas_allocator.cpp
        src/shadows/atlas/shadow_atlas_manager.cpp
        src/shadows/atlas/shadow_view_range_table.cpp
        src/shadows/atlas/shadow_change_journal.cpp
 "src/graphics/assets/loading/cpu_load_workers.cpp" "src/assets/asset_file_importer.cpp")

find_package(Threads REQUIRED)
find_package(assimp CONFIG REQUIRED)
find_package(Stb REQUIRED)

target_link_libraries(
    omega_engine
    PUBLIC
        ographics::oplatform
        ographics::ogfx
        ographics::orendergraph
        ographics::orenderer
        ographics::omega_engine_core

    PRIVATE
        assimp::assimp
        Threads::Threads
)

include(
    "${CMAKE_SOURCE_DIR}/cmake/Shaders.cmake"
)

ogfx_compile_shaders(
    omega_engine
)

target_precompile_headers(
    omega_engine
    PRIVATE
        <cstdint>
        <vector>
        <array>
        <memory>
        <string>
        <unordered_map>
        <unordered_set>
        <functional>
        <optional>
        <algorithm>
        <cmath>
        <utility>
        <type_traits>
        <mutex>
)
