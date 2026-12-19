find_package(glfw3 CONFIG REQUIRED)
find_package(Vulkan REQUIRED)

add_library(omega_editor_imgui STATIC src/vulkan/vk_imgui_layer.cpp)
og_register(omega_editor_imgui)

target_include_directories(omega_editor_imgui PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_definitions(omega_editor_imgui PRIVATE OMEGA_ASSET_DIR="${omega_editor_SOURCE_DIR}/assets")

target_link_libraries(omega_editor_imgui
    PUBLIC
        imgui::imgui
    PRIVATE
        omega_editor_ui
        omega_graphics::omega_graphics
        ogfx::ogfx
        oplatform::oplatform
        glfw
        Vulkan::Vulkan
)
