target_sources(
    omega_editor
    PRIVATE
        ui/vk_imgui_layer.cpp
        
 "../../ui/style.cpp" "../../ui/fonts.cpp" "../../widgets/component_header.cpp" "../../layout/status_bar.cpp" "../../panels/inspector_panel.cpp" "../../inspectors/editor_camera_inspector.cpp" "../../panels/mesh_assets_panel.cpp" "../../inspectors/mesh_inspector.cpp" "../../assets/mesh_thumbnail_cache.cpp")

find_package(Vulkan REQUIRED)

target_link_libraries(
    omega_editor
    PRIVATE
        Vulkan::Vulkan
)