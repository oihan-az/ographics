target_sources(
    omega_editor
    PRIVATE
        ui/vk_imgui_layer.cpp
 "../../widgets/asset_inspection.cpp" "../../panels/asset_settings_panel.cpp" "../../panels/model_assets_panel.cpp" "../../rendering/model_preview.cpp" "../../inspectors/model_inspector.cpp" "../../widgets/search_bar.cpp" "../../layout/title_bar.cpp" "../../layout/main_menu_bar.cpp" "../../rendering/highlight_draw_list.cpp" "../../component_highlight/component_highlight_registry.cpp" "../../component_highlight/highlights/point_light_highlight.cpp" "../../component_highlight/highlights/renderable_highlight.cpp" "../../component_highlight/register_component_highlights.cpp" "../../rendering/selection_highlight_feature.cpp" "../../component_highlight/highlights/spot_light_highlight.cpp" "../../component_highlight/highlights/directional_light_highlight.cpp" "../../component_highlight/highlights/camera_highlight.cpp" "../../layout/viewport_overlay_settings.cpp" "../../layout/viewport_snap_settings.cpp" "../../rendering/splash_pipeline.cpp" "../../startup/splash_screen.cpp" "../../editor_application.cpp")

find_package(Vulkan REQUIRED)

target_link_libraries(
    omega_editor
    PRIVATE
        Vulkan::Vulkan
)