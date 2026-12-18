cmake_minimum_required(VERSION 3.25)
include("${CMAKE_CURRENT_LIST_DIR}/cmake/Module.cmake")
og_prepare("${CMAKE_CURRENT_SOURCE_DIR}")
project(omega_engine VERSION "${OG_MODULE_VERSION}" LANGUAGES CXX)
og_require_option(OMEGA_ENGINE_GRAPHICS_BACKEND VULKAN)
og_require_option(OMEGA_ENGINE_PLATFORM_BACKEND GLFW)
og_require_option(OGFX_BACKEND "${OMEGA_ENGINE_GRAPHICS_BACKEND}")
og_require_option(OPLATFORM_BACKEND "${OMEGA_ENGINE_PLATFORM_BACKEND}")
og_require_option(OPLATFORM_GRAPHICS_BACKEND "${OMEGA_ENGINE_GRAPHICS_BACKEND}")
og_require_option(OMEGA_CLIP_DEPTH_ZERO_TO_ONE 1)
og_require_option(OMEGA_PROJECTION_FLIP_Y 1)
og_require_option(OMEGA_PROJECTION_LEFT_HANDED 0)

og_require_dependencies()
og_check_target_option(ogfx::ogfx OG_BACKEND "${OMEGA_ENGINE_GRAPHICS_BACKEND}")
og_check_target_option(oplatform::oplatform OG_PLATFORM_BACKEND "${OMEGA_ENGINE_PLATFORM_BACKEND}")
og_check_target_option(oplatform::oplatform OG_BACKEND "${OMEGA_ENGINE_GRAPHICS_BACKEND}")
og_check_target_option(omega_engine_core::omega_engine_core OG_CLIP_DEPTH "${OMEGA_CLIP_DEPTH_ZERO_TO_ONE}")
og_check_target_option(omega_engine_core::omega_engine_core OG_FLIP_Y "${OMEGA_PROJECTION_FLIP_Y}")
og_check_target_option(omega_engine_core::omega_engine_core OG_LEFT_HANDED "${OMEGA_PROJECTION_LEFT_HANDED}")

add_library(omega_engine STATIC)

og_register(omega_engine)

target_compile_features(
    omega_engine
    PUBLIC
        cxx_std_20
)

target_include_directories(
    omega_engine
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

target_sources(
    omega_engine
    PRIVATE
        src/engine/engine.cpp

        src/project/project.cpp
        src/project/project_serializer.cpp
        src/project/project_system.cpp
        src/project/project_validation.cpp

        src/scene/scene.cpp
        src/scene/scene_serializer.cpp
        src/entity_hierarchy/entity_hierarchy_serializer.cpp
        src/prefab/prefab_system.cpp

        src/project/assets/project_asset_registry.cpp
        src/project/assets/project_asset_system.cpp
        src/asset_serializer/asset_serialization_registry.cpp
        src/asset_serializer/serializers/graphics_asset_serializer.cpp
        src/asset_serializer/serializers/mesh_asset_persistence.cpp
        src/asset_serializer/serializers/texture_asset_persistence.cpp
        src/asset_serializer/serializers/opaque_material_asset_persistence.cpp
        src/asset_serializer/serializers/pbr_opaque_material_asset_persistence.cpp
        src/asset_serializer/serializers/model_asset_persistence.cpp
        src/asset_serializer/serializers/prefab_asset_persistence.cpp
        src/asset_serializer/register_asset_serializers.cpp
        src/asset_serializer/serializers/model_serializer.cpp
        src/asset_serializer/serializers/opaque_material_serializer.cpp
        src/asset_serializer/serializers/pbr_opaque_material_serializer.cpp

        src/component_serializer/register_component_serializers.cpp
        src/component_serializer/serializers/pbr_opaque_renderable_serializer.cpp
        src/component_serializer/serializers/shadow_caster_serializer.cpp
        src/component_serializer/serializers/atmosphere_serializer.cpp
        src/component_serializer/serializers/directional_light_serializer.cpp
        src/component_serializer/serializers/directional_shadow_serializer.cpp
        src/component_serializer/serializers/name_serializer.cpp
        src/component_serializer/serializers/orthogonal_camera_serializer.cpp
        src/component_serializer/serializers/perspective_camera_serializer.cpp
        src/component_serializer/serializers/point_light_serializer.cpp
        src/component_serializer/serializers/point_shadow_serializer.cpp
        src/component_serializer/serializers/shadow_settings_serializer.cpp
        src/component_serializer/serializers/spot_light_serializer.cpp
        src/component_serializer/serializers/spot_shadow_serializer.cpp
        src/component_serializer/serializers/transform_serializer.cpp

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

        src/graphics/pipelines/scene_pipeline_registry.cpp
        src/graphics/pipelines/scene_presentation_pipeline.cpp
        src/graphics/pipelines/pbr_pipeline/pbr_pipeline.cpp
        src/graphics/pipelines/unlit_pipeline/unlit_pipeline.cpp
        src/graphics/features/geometry/pbr_opaque_feature.cpp
        src/graphics/features/geometry/unlit_feature.cpp
        src/graphics/features/presentation/to_swapchain_feature.cpp
        src/graphics/features/environment/environment_map_gen.cpp
        src/graphics/features/environment/atmosphere_selection.cpp
        src/graphics/features/environment/skybox_feature.cpp
        src/graphics/features/post_processing/dithering_feature.cpp
        src/graphics/features/environment/environment_prefilter_feature.cpp
        src/graphics/features/environment/brdf_lut_gen.cpp
        src/graphics/features/environment/irradiance_map_gen.cpp
        src/graphics/features/post_processing/tone_mapping_feature.cpp
        src/graphics/features/post_processing/auto_exposure_feature.cpp
        src/graphics/features/shadows/shadow_map_gen.cpp
        src/graphics/features/lighting/light_data_feature.cpp
        src/graphics/features/shadows/shadow_data_feature.cpp
        src/graphics/features/volumetric/volumetric_fog_feature.cpp

        src/graphics/resources/gpu_dynamic_buffer.cpp

        src/graphics/performance/gpu_memory_monitor.cpp

        src/loader/loader.cpp
        "src/assets/assimp/assimp_importer.cpp"
        src/assets/texture_loader.cpp

        src/model/model_system.cpp
        src/model/model_import_context.cpp
        src/model/model_material_import_registry.cpp
        src/model/model_primitive_registry.cpp
        src/model/register_model_materials.cpp
        src/model/materials/pbr_opaque_model_material.cpp

        src/shadows/shadow_cascades.cpp
        src/shadows/shadow_lod.cpp
        src/shadows/atlas/shadow_atlas_allocator.cpp
        src/shadows/atlas/shadow_atlas_manager.cpp
        src/shadows/atlas/shadow_view_range_table.cpp
        src/shadows/atlas/shadow_change_journal.cpp
        src/graphics/assets/loading/cpu_load_workers.cpp
        src/assets/asset_file_importer.cpp
        src/assets/register_asset_file_importers.cpp
        src/assets/importers/texture_file_importer.cpp
        src/assets/importers/mesh_file_importer.cpp
        src/assets/importers/model_file_importer.cpp
)

find_package(Threads REQUIRED)
find_package(assimp CONFIG REQUIRED)
find_package(Stb REQUIRED)
find_package(nlohmann_json CONFIG REQUIRED)

target_link_libraries(
    omega_engine
    PUBLIC
        oplatform::oplatform
        ogfx::ogfx
        orendergraph::orendergraph
        orenderer::orenderer
        omega_engine_core::omega_engine_core
        nlohmann_json::nlohmann_json

    PRIVATE
        assimp::assimp
        Threads::Threads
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

find_package(glm CONFIG REQUIRED)
target_link_libraries(omega_engine PRIVATE glm::glm)
target_include_directories(omega_engine PRIVATE ${Stb_INCLUDE_DIR} ${Stb_INCLUDE_DIRS})

set_target_properties(omega_engine PROPERTIES OG_BACKEND "${OMEGA_ENGINE_GRAPHICS_BACKEND}" OG_PLATFORM_BACKEND "${OMEGA_ENGINE_PLATFORM_BACKEND}")

include(cmake/Shaders.cmake)
og_compile_shaders(omega_engine BACKEND "${OMEGA_ENGINE_GRAPHICS_BACKEND}")
include(GNUInstallDirs)
get_target_property(_shader_output omega_engine OG_SHADER_OUTPUT_DIR)
install(DIRECTORY "${_shader_output}/" DESTINATION "${CMAKE_INSTALL_DATADIR}/omega_engine/shaders/$<CONFIG>" FILES_MATCHING PATTERN "*.spv")
install(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/assets/shaders/" DESTINATION "${CMAKE_INSTALL_DATADIR}/omega_engine/shader-source")

og_install_library(omega_engine)

og_add_optional_targets()
