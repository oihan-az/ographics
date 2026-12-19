add_library(omega_editor_preview STATIC
    src/rendering/preview_pipeline.cpp
    src/rendering/preview_scene.cpp
    src/rendering/providers/mesh_preview_provider.cpp
    src/rendering/providers/prefab_preview_provider.cpp
    src/assets/register_thumbnail_type.cpp
    src/assets/rendered_thumbnail_cache.cpp
    src/assets/thumbnail_image.cpp
    src/assets/texture_thumbnail_cache.cpp
    src/assets/texture_preview_format.cpp
    src/rendering/preview_renderer.cpp
)
og_register(omega_editor_preview)

target_include_directories(omega_editor_preview
    PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include"
    PRIVATE "${omega_editor_SOURCE_DIR}/include"
)
target_link_libraries(omega_editor_preview
    PUBLIC
        omega_graphics::omega_graphics
        omega_scene::omega_scene
        omega_serialization::omega_serialization
        imgui::imgui
    PRIVATE
        omega_editor_imgui
)
