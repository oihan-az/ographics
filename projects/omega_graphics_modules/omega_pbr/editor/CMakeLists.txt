og_resolve(omega_pbr "0.1.0")

add_library(omega_pbr_editor STATIC)
add_library(omega_pbr_editor::omega_pbr_editor ALIAS omega_pbr_editor)
target_compile_features(omega_pbr_editor PUBLIC cxx_std_20)

target_include_directories(omega_pbr_editor
    PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include"
    PRIVATE "${omega_editor_SOURCE_DIR}/include"
)
target_sources(omega_pbr_editor PRIVATE
    src/asset_authoring/authorers/opaque_material_authoring.cpp
    src/asset_authoring/authorers/pbr_opaque_material_authoring.cpp
    src/assimp/materials/opaque_material_reader.cpp
    src/assimp/materials/pbr_opaque_material_reader.cpp
    src/component_editor/editors/atmosphere_editor.cpp
    src/component_editor/editors/directional_light_editor.cpp
    src/component_editor/editors/directional_shadow_editor.cpp
    src/component_editor/editors/pbr_opaque_renderable_editor.cpp
    src/component_editor/editors/point_light_editor.cpp
    src/component_editor/editors/point_shadow_editor.cpp
    src/component_editor/editors/shadow_caster_editor.cpp
    src/component_editor/editors/spot_light_editor.cpp
    src/component_editor/editors/spot_shadow_editor.cpp
    src/component_editor/register_component_editors.cpp
    src/component_highlight/highlights/directional_light_highlight.cpp
    src/component_highlight/highlights/point_light_highlight.cpp
    src/component_highlight/highlights/spot_light_highlight.cpp
    src/component_highlight/register_component_highlights.cpp
    src/material_editor/editors/opaque_material_editor.cpp
    src/material_editor/editors/pbr_opaque_material_editor.cpp
    src/material_editor/register_material_editors.cpp
    src/model/materials/opaque_model_material.cpp
    src/model/materials/pbr_opaque_model_material.cpp
    src/pbr_editor_module.cpp
    src/render_feature_editor/editors/shadow_map_gen_editor.cpp
    src/render_feature_editor/editors/volumetric_fog_editor.cpp
    src/render_feature_editor/register_render_feature_editors.cpp
    src/rendering/constant_cubemap_feature.cpp
    src/rendering/create_preview_pipeline.cpp
    src/rendering/empty_shadow_data_feature.cpp
    src/rendering/pipelines/pbr_preview_pipeline.cpp
    src/rendering/providers/pbr_opaque_prefab_preview.cpp
    src/rendering/providers/pbr_opaque_preview_provider.cpp
    src/rendering/register_debug_visualizations.cpp
    src/rendering/register_preview_providers.cpp
    src/rendering/shadow_cascade_visualization.cpp
    src/rendering/static_light_data_feature.cpp
    src/scene_template/default_scene_environment.cpp
    src/scene_template/register_scene_templates.cpp
    src/scene_template/templates/basic_scene_template.cpp
    src/scene_template/templates/sponza_scene_template.cpp
)
target_link_libraries(omega_pbr_editor PRIVATE
    omega_engine::omega_engine
    omega_graphics::omega_graphics
    omega_importing::omega_importing
    omega_pbr::omega_pbr
    omega_editor_ui
    omega_editor_preview
    glm::glm
)

get_target_property(_pbr_shader_sources omega_pbr::omega_pbr OG_SHADER_SOURCE_DIR)
og_compile_shaders(omega_pbr_editor BACKEND "${OMEGA_EDITOR_GRAPHICS_BACKEND}" INCLUDE_DIRS "${_pbr_shader_sources}")

add_library(omega_pbr_plugin MODULE src/plugin_entry.cpp)
target_link_libraries(omega_pbr_plugin PRIVATE omega_pbr_editor omega_editor_sdk)
omega_stage_editor_plugin(omega_pbr_plugin)
og_stage_module_shaders(omega_editor omega_pbr)
og_stage_module_shaders(omega_editor omega_pbr_editor)
