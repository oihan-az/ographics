add_executable(omega_editor)

target_compile_definitions(
    omega_editor 
    PRIVATE
        OMEGA_ASSET_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets"
)

target_include_directories(
    omega_editor
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_sources(
    omega_editor
    PRIVATE
        "main.cpp"
        "src/editor.cpp"
        "src/rendering/ui_pipeline.cpp"
        "src/rendering/ui_feature.cpp"

        "src/rendering/preview_pipeline.cpp"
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
        "src/panels/model_assets_panel.cpp"
        "src/inspectors/model_inspector.cpp"
        "src/rendering/model_preview.cpp"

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
 )

find_package(imgui CONFIG REQUIRED)
find_package(imguizmo CONFIG REQUIRED)

target_link_libraries(
    omega_editor
    PRIVATE
        ographics::oplatform
        ographics::ogfx
        ographics::orendergraph
        ographics::orenderer
        ographics::omega_engine_core
        omega_engine
        imgui::imgui
        imguizmo::imguizmo
)

if(OGRAPHICS_API STREQUAL "VULKAN")

    add_subdirectory(src/backends/vulkan)

else()

    message(FATAL_ERROR "Unsupported OGRAPHICS_API : ${OGRAPHICS_API }")

endif()

include(
    "${CMAKE_SOURCE_DIR}/cmake/Shaders.cmake"
)

ogfx_compile_shaders(
    omega_editor
)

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
