cmake_minimum_required(VERSION 3.25)
include("${CMAKE_CURRENT_LIST_DIR}/cmake/Module.cmake")
og_prepare("${CMAKE_CURRENT_SOURCE_DIR}")
project(omega_graphics VERSION "${OG_MODULE_VERSION}" LANGUAGES CXX)

og_require_option(OGFX_BACKEND VULKAN)
og_require_option(OPLATFORM_GRAPHICS_BACKEND VULKAN)
og_require_dependencies()

add_library(omega_graphics STATIC)
og_register(omega_graphics)
target_include_directories(omega_graphics PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)
target_sources(omega_graphics PRIVATE
    src/asset_serializer/register_asset_serializers.cpp
    src/asset_serializer/serializers/graphics_asset_serializer.cpp
    src/asset_serializer/serializers/mesh_asset_persistence.cpp
    src/asset_serializer/serializers/texture_asset_persistence.cpp
    src/assets/assets/material/material_binding_cache.cpp
    src/assets/assets/mesh/mesh_backend.cpp
    src/assets/assets/mesh/mesh_metadata.cpp
    src/assets/assets/texture/gpu_texture_representation.cpp
    src/assets/assets/texture/texture_backend.cpp
    src/assets/assets/texture/texture_metadata.cpp
    src/assets/graphics_asset_system.cpp
    src/assets/graphics_asset_usage_system.cpp
    src/assets/lifetime/gpu_submission_tracker.cpp
    src/assets/loading/cpu_load_workers.cpp
    src/assets/loading/processed_asset_store.cpp
    src/assets/upload/gpu_upload_manager.cpp
    src/camera/camera_system.cpp
    src/camera/matrix_camera.cpp
    src/component_serializer/serializers/orthogonal_camera_serializer.cpp
    src/component_serializer/serializers/perspective_camera_serializer.cpp
    src/features/presentation/to_swapchain_feature.cpp
    src/frustum/frustum.cpp
    src/graphics_system.cpp
    src/loader/loader.cpp
    src/mesh/mesh_asset.cpp
    src/mesh/mesh_primitives.cpp
    src/mesh/vertex.cpp
    src/performance/gpu_memory_monitor.cpp
    src/pipelines/scene_pipeline_registry.cpp
    src/pipelines/scene_presentation_pipeline.cpp
    src/resources/gpu_dynamic_buffer.cpp
    src/texture/texture_asset.cpp
)
target_link_libraries(omega_graphics PUBLIC
    ogfx::ogfx
    oplatform::oplatform
    orendergraph::orendergraph
    orenderer::orenderer
    omega_engine_core::omega_engine_core
    omega_ecs::omega_ecs
    omega_assets::omega_assets
    omega_scene::omega_scene
    omega_serialization::omega_serialization
)
find_package(Threads REQUIRED)
find_package(glm CONFIG REQUIRED)
target_link_libraries(omega_graphics PRIVATE Threads::Threads glm::glm)

include(GNUInstallDirs)
set_property(TARGET omega_graphics PROPERTY OG_SHADER_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/assets/shaders")
install(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/assets/shaders/" DESTINATION "${CMAKE_INSTALL_DATADIR}/omega_graphics/shader-source")

og_install_library(omega_graphics)
og_add_optional_targets()
