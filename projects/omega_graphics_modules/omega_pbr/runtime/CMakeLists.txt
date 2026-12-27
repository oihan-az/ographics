cmake_minimum_required(VERSION 3.25)
include("${CMAKE_CURRENT_LIST_DIR}/cmake/Module.cmake")
og_prepare("${CMAKE_CURRENT_SOURCE_DIR}")
project(omega_pbr VERSION "${OG_MODULE_VERSION}" LANGUAGES CXX)

og_require_dependencies()

add_library(omega_pbr STATIC)
og_register(omega_pbr)
target_include_directories(omega_pbr PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)
target_sources(omega_pbr PRIVATE
    src/asset_serializer/serializers/opaque_material_asset_persistence.cpp
    src/asset_serializer/serializers/opaque_material_serializer.cpp
    src/asset_serializer/serializers/pbr_opaque_material_asset_persistence.cpp
    src/asset_serializer/serializers/pbr_opaque_material_serializer.cpp
    src/atmosphere/atmosphere_serializer.cpp
    src/ibl/ibl_runtime.cpp
    src/component_serializer/serializers/directional_light_serializer.cpp
    src/component_serializer/serializers/directional_shadow_serializer.cpp
    src/component_serializer/serializers/pbr_opaque_renderable_serializer.cpp
    src/component_serializer/serializers/point_light_serializer.cpp
    src/component_serializer/serializers/point_shadow_serializer.cpp
    src/component_serializer/serializers/shadow_caster_serializer.cpp
    src/component_serializer/serializers/shadow_settings_serializer.cpp
    src/component_serializer/serializers/spot_light_serializer.cpp
    src/component_serializer/serializers/spot_shadow_serializer.cpp
    src/features/environment/atmosphere_selection.cpp
    src/features/environment/brdf_lut_gen.cpp
    src/features/environment/environment_map_gen.cpp
    src/features/environment/environment_prefilter_feature.cpp
    src/features/environment/irradiance_map_gen.cpp
    src/features/environment/skybox_feature.cpp
    src/features/geometry/pbr_opaque_feature.cpp
    src/features/lighting/light_data_feature.cpp
    src/features/post_processing/auto_exposure_feature.cpp
    src/features/post_processing/dithering_feature.cpp
    src/features/post_processing/tone_mapping_feature.cpp
    src/features/shadows/shadow_data_feature.cpp
    src/features/shadows/shadow_map_gen.cpp
    src/features/volumetric/volumetric_fog_feature.cpp
    src/pipelines/pbr_pipeline/pbr_component_serializers.cpp
    src/pipelines/pbr_pipeline/pbr_pipeline.cpp
    src/pipelines/pbr_pipeline/pbr_pipeline_configuration.cpp
    src/pipelines/pbr_pipeline/pbr_runtime_module.cpp
    src/pipelines/pbr_pipeline/lights_runtime.cpp
    src/pipelines/pbr_pipeline/shadows_runtime.cpp
    src/pipelines/pbr_pipeline/pbr_surface_runtime.cpp
    src/pipelines/pbr_pipeline/atmosphere_runtime.cpp
    src/pipelines/pbr_pipeline/tone_mapping_runtime.cpp
    src/pipelines/pbr_pipeline/volumetric_fog_runtime.cpp
    src/pipelines/pbr_pipeline/pbr_pipeline_runtime.cpp
    src/shadows/atlas/shadow_atlas_allocator.cpp
    src/shadows/atlas/shadow_atlas_manager.cpp
    src/shadows/atlas/shadow_change_journal.cpp
    src/shadows/atlas/shadow_view_range_table.cpp
    src/shadows/shadow_cascades.cpp
    src/shadows/shadow_lod.cpp
)
target_link_libraries(omega_pbr PUBLIC
    omega_graphics::omega_graphics
)
find_package(glm CONFIG REQUIRED)
target_link_libraries(omega_pbr PRIVATE glm::glm)

include(cmake/Shaders.cmake)
og_compile_shaders(omega_pbr BACKEND VULKAN)
include(GNUInstallDirs)
get_target_property(_shader_output omega_pbr OG_SHADER_OUTPUT_DIR)
install(DIRECTORY "${_shader_output}/" DESTINATION "${CMAKE_INSTALL_DATADIR}/omega_pbr/shaders/$<CONFIG>" FILES_MATCHING PATTERN "*.spv")
install(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/assets/shaders/" DESTINATION "${CMAKE_INSTALL_DATADIR}/omega_pbr/shader-source")

og_install_library(omega_pbr)
og_add_optional_targets()
