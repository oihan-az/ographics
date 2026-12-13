target_sources(
    omega_editor
    PRIVATE
        ui/vk_imgui_layer.cpp
 "../../widgets/asset_inspection.cpp" "../../panels/asset_settings_panel.cpp")

find_package(Vulkan REQUIRED)

target_link_libraries(
    omega_editor
    PRIVATE
        Vulkan::Vulkan
)