target_sources(
    omega_editor
    PRIVATE
        ui/vk_imgui_layer.cpp
 "../../widgets/asset_inspection.cpp" "../../panels/asset_settings_panel.cpp" "../../panels/model_assets_panel.cpp" "../../rendering/model_preview.cpp" "../../inspectors/model_inspector.cpp" "../../widgets/search_bar.cpp" "../../layout/title_bar.cpp" "../../layout/main_menu_bar.cpp")

find_package(Vulkan REQUIRED)

target_link_libraries(
    omega_editor
    PRIVATE
        Vulkan::Vulkan
)