cmake_minimum_required(VERSION 3.25)
include("${CMAKE_CURRENT_LIST_DIR}/cmake/Module.cmake")
og_prepare("${CMAKE_CURRENT_SOURCE_DIR}")
project(omega_editor VERSION "${OG_MODULE_VERSION}" LANGUAGES CXX)
og_require_option(OMEGA_EDITOR_GRAPHICS_BACKEND VULKAN)
og_require_option(OMEGA_EDITOR_PLATFORM_BACKEND GLFW)
og_require_option(OMEGA_ENGINE_GRAPHICS_BACKEND "${OMEGA_EDITOR_GRAPHICS_BACKEND}")
og_require_option(OMEGA_ENGINE_PLATFORM_BACKEND "${OMEGA_EDITOR_PLATFORM_BACKEND}")
og_require_option(OGFX_BACKEND "${OMEGA_EDITOR_GRAPHICS_BACKEND}")
og_require_option(OPLATFORM_BACKEND "${OMEGA_EDITOR_PLATFORM_BACKEND}")
og_require_option(OPLATFORM_GRAPHICS_BACKEND "${OMEGA_EDITOR_GRAPHICS_BACKEND}")

og_require_dependencies()
og_check_target_option(omega_engine::omega_engine OG_BACKEND "${OMEGA_EDITOR_GRAPHICS_BACKEND}")
og_check_target_option(omega_engine::omega_engine OG_PLATFORM_BACKEND "${OMEGA_EDITOR_PLATFORM_BACKEND}")
og_check_target_option(ogfx::ogfx OG_BACKEND "${OMEGA_EDITOR_GRAPHICS_BACKEND}")
og_check_target_option(oplatform::oplatform OG_PLATFORM_BACKEND "${OMEGA_EDITOR_PLATFORM_BACKEND}")

add_executable(omega_editor)

og_register(omega_editor)

target_compile_definitions(
    omega_editor 
    PRIVATE
        OMEGA_ASSET_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets"
)

target_include_directories(
    omega_editor
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

set(OMEGA_EDITOR_PROJECT_STATE_SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/src/settings/editor_settings_serializer.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/settings/editor_storage_paths.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/project/recent_projects.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/startup/project_startup.cpp"
)

set(OMEGA_EDITOR_SCENE_TEMPLATE_SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/src/scene_template/scene_template_registry.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/scene_template/register_scene_templates.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/scene_template/default_scene_environment.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/scene_template/templates/basic_scene_template.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/scene_template/templates/sponza_scene_template.cpp"
)

target_sources(
    omega_editor
    PRIVATE
        ${OMEGA_EDITOR_PROJECT_STATE_SOURCES}
        ${OMEGA_EDITOR_SCENE_TEMPLATE_SOURCES}
        "main.cpp"
        "src/editor.cpp"
        "src/inspectors/inspector_registry.cpp"
        "src/inspectors/register_inspectors.cpp"
        "src/inspectors/asset_inspector.cpp"
        "src/selection/asset_selection_registry.cpp"
        "src/selection/register_asset_selection_handlers.cpp"
        "src/selection/handlers/mesh_selection_handler.cpp"
        "src/selection/handlers/texture_selection_handler.cpp"
        "src/selection/handlers/prefab_selection_handler.cpp"
        "src/selection/handlers/material_selection_handler.cpp"
        "src/scene/scene_document.cpp"
        "src/scene/scene_dialog.cpp"
        "src/rendering/editor_pipeline.cpp"
        "src/rendering/register_debug_visualizations.cpp"
        "src/rendering/shadow_cascade_visualization.cpp"
        "src/rendering/wireframe_pipeline.cpp"
        "src/rendering/wireframe_feature.cpp"
        "src/rendering/ui_feature.cpp"

        "src/rendering/preview_pipeline.cpp"
        "src/rendering/preview_scene.cpp"
        "src/rendering/create_preview_pipeline.cpp"
        "src/rendering/pipelines/pbr_preview_pipeline.cpp"
        "src/rendering/register_preview_providers.cpp"
        "src/rendering/providers/mesh_preview_provider.cpp"
        "src/rendering/providers/prefab_preview_provider.cpp"
        "src/rendering/providers/pbr_opaque_preview_provider.cpp"
        "src/rendering/providers/pbr_opaque_prefab_preview.cpp"
        "src/rendering/static_light_data_feature.cpp"
        "src/rendering/empty_shadow_data_feature.cpp"
        "src/rendering/constant_cubemap_feature.cpp"

        "src/layout/panel_slot.cpp"
        "src/layout/panel.cpp"
        "src/layout/camera_viewport.cpp"
        "src/layout/viewport_toolbar.cpp"
        "src/layout/tabbed_panel.cpp"
        "src/layout/property_section.cpp"
        "src/panels/hierarchy_panel.cpp"
        "src/panels/inspector_panel.cpp"
        "src/inspectors/entity_inspector.cpp"
        "src/inspectors/material_inspector.cpp"
        "src/inspectors/texture_inspector.cpp"
        "src/inspectors/editor_camera_inspector.cpp"
        "src/panels/render_features_panel.cpp"
        "src/panels/performance_panel.cpp"
        "src/panels/texture_assets_panel.cpp"
        "src/panels/material_assets_panel.cpp"
        "src/panels/prefab_assets_panel.cpp"
        "src/inspectors/prefab_inspector.cpp"

        "src/icons/icons.cpp"
        "src/gizmos/transform_gizmo.cpp"
        "src/camera/editor_camera_controller.cpp"

        "src/component_editor/component_editor_registry.cpp"
        "src/component_editor/register_component_editors.cpp"
        "src/component_editor/editors/atmosphere_editor.cpp"
        "src/component_editor/editors/directional_light_editor.cpp"
        "src/component_editor/editors/directional_shadow_editor.cpp"
        "src/component_editor/editors/orthogonal_camera_editor.cpp"
        "src/component_editor/editors/perspective_camera_editor.cpp"
        "src/component_editor/editors/point_light_editor.cpp"
        "src/component_editor/editors/point_shadow_editor.cpp"
        "src/component_editor/editors/shadow_caster_editor.cpp"
        "src/component_editor/editors/spot_light_editor.cpp"
        "src/component_editor/editors/spot_shadow_editor.cpp"
        "src/component_editor/editors/transform_editor.cpp"
        "src/component_editor/editors/pbr_opaque_renderable_editor.cpp"

        "src/render_feature_editor/render_feature_editor_registry.cpp"
        "src/render_feature_editor/register_render_feature_editors.cpp"
        "src/render_feature_editor/editors/shadow_map_gen_editor.cpp"
        "src/render_feature_editor/editors/volumetric_fog_editor.cpp"

        "src/asset_authoring/asset_authoring_registry.cpp"
        "src/asset_authoring/register_asset_authoring.cpp"
        "src/asset_authoring/authorers/opaque_material_authoring.cpp"
        "src/asset_authoring/authorers/pbr_opaque_material_authoring.cpp"
        "src/asset_authoring/authorers/prefab_authoring.cpp"

        "src/material_editor/material_editor_registry.cpp"
        "src/material_editor/register_material_editors.cpp"
        "src/material_editor/editors/opaque_material_editor.cpp"
        "src/material_editor/editors/pbr_opaque_material_editor.cpp"

        "src/ui/style.cpp"
        "src/ui/fonts.cpp"
        "src/widgets/component_header.cpp"
        "src/layout/status_bar.cpp"
        "src/panels/mesh_assets_panel.cpp"
        "src/inspectors/mesh_inspector.cpp"
        "src/assets/rendered_thumbnail_cache.cpp"

        "src/assets/thumbnail_image.cpp"
        "src/assets/texture_thumbnail_cache.cpp"
        "src/assets/texture_preview_format.cpp"

        "src/widgets/asset_browser.cpp"
 
        "src/widgets/asset_inspection.cpp"
        "src/panels/asset_settings_panel.cpp"
        "src/widgets/search_bar.cpp"
        "src/layout/title_bar.cpp"
        "src/layout/main_menu_bar.cpp"
        "src/rendering/highlight_draw_list.cpp"
        "src/component_highlight/component_highlight_registry.cpp"
        "src/component_highlight/highlights/point_light_highlight.cpp"
        "src/component_highlight/highlights/renderable_highlight.cpp"
        "src/component_highlight/register_component_highlights.cpp"
        "src/rendering/selection_highlight_feature.cpp"
        "src/component_highlight/highlights/spot_light_highlight.cpp"
        "src/component_highlight/highlights/directional_light_highlight.cpp"
        "src/component_highlight/highlights/camera_highlight.cpp"
        "src/layout/viewport_overlay_settings.cpp"
        "src/layout/viewport_snap_settings.cpp"
        "src/rendering/ui_only_pipeline.cpp"
        "src/startup/splash_screen.cpp"
        "src/startup/project_launcher.cpp"
        "src/editor_application.cpp"
)

find_package(imgui CONFIG REQUIRED)
find_package(imguizmo CONFIG REQUIRED)
find_package(nlohmann_json CONFIG REQUIRED)

target_link_libraries(
    omega_editor
    PRIVATE
        oplatform::oplatform
        ogfx::ogfx
        orendergraph::orendergraph
        orenderer::orenderer
        omega_engine_core::omega_engine_core
        omega_ecs::omega_ecs
        omega_serialization::omega_serialization
        omega_scene::omega_scene
        omega_graphics::omega_graphics
        omega_pbr::omega_pbr
        omega_project::omega_project
        omega_engine::omega_engine
        omega_importing::omega_importing
        imgui::imgui
        imguizmo::imguizmo
        nlohmann_json::nlohmann_json
)

if(OMEGA_EDITOR_GRAPHICS_BACKEND STREQUAL "VULKAN")

    add_subdirectory(src/backends/vulkan)

else()

    message(FATAL_ERROR "Unsupported OMEGA_EDITOR_GRAPHICS_BACKEND : ${OMEGA_EDITOR_GRAPHICS_BACKEND }")

endif()

target_precompile_headers(
    omega_editor
    PRIVATE
        <imgui.h>

        <cstdint>
        <vector>
        <array>
        <memory>
        <string>
        <string_view>
        <unordered_map>
        <functional>
        <optional>
        <algorithm>
        <cmath>
        <utility>
)

find_package(glm CONFIG REQUIRED)
find_package(glfw3 CONFIG REQUIRED)
find_package(Threads REQUIRED)
target_link_libraries(omega_editor PRIVATE glm::glm glfw Threads::Threads)

include(cmake/Shaders.cmake)
get_target_property(_pbr_shader_sources omega_pbr::omega_pbr OG_SHADER_SOURCE_DIR)
og_compile_shaders(omega_editor BACKEND "${OMEGA_EDITOR_GRAPHICS_BACKEND}" INCLUDE_DIRS "${_pbr_shader_sources}")
og_stage_module_shaders(omega_editor omega_pbr)

og_add_optional_targets()
