#ifndef OMEGA_EDITOR_UI_ICONS_HPP
#define OMEGA_EDITOR_UI_ICONS_HPP

#include <imgui.h>

namespace omega_editor::icons
{

using DrawIcon = void (*)(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);

// Omega icons
void draw_omega(ImDrawList* draw_list, ImVec2 position, float size);

// Window icons
void draw_fullscreen(ImDrawList* draw, ImVec2 center, bool fullscreen, ImU32 color);
void draw_chevron(ImDrawList* draw, ImVec2 center, bool down, ImU32 color);
void draw_minimize(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);
void draw_maximize(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);
void draw_restore(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);
void draw_expanded_view(ImDrawList* draw, ImVec2 center, bool expanded, ImU32 color);

// Utility icons
void draw_disclosure(ImDrawList* draw_list, ImVec2 position, float size, bool opened, ImU32 color);
void draw_close(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);
void draw_warning(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);
void draw_plus(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);
void draw_rename(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);
void draw_delete(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);
void draw_delete_hierarchy(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);
void draw_navigation(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);
void draw_keyboard(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);
void draw_search(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);
void draw_list(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);
void draw_grid(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);
void draw_info(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);
void draw_overlays(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);
void draw_settings(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);
void draw_pipeline(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);
void draw_module(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);
void draw_lock(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);
void draw_reset(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);
void draw_history(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);
void draw_open_folder(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);
void draw_pin(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);
void draw_pin_filled(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);
void draw_copy(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);
void draw_save(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);

// Viewport icons
void draw_camera(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);
void draw_translate(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);
void draw_rotate(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);
void draw_scale(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);
void draw_snap(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);

// Asset browser
void draw_mesh_asset(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);
void draw_texture_asset(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);
void draw_material_asset(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);

// Entities
void draw_entity(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);

// Component icons
void draw_default_component(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);
void draw_transform(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);
void draw_directional_light(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);
void draw_spot_light(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);
void draw_point_light(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);
void draw_directional_shadow(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);
void draw_spot_shadow(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);
void draw_point_shadow(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);
void draw_shadow_caster(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);
void draw_perspective_camera(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);
void draw_orthographic_camera(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);
void draw_model(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);
void draw_prefab(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);
void draw_atmosphere(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);

// Render features icons
void draw_shadow_map_generation(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);
void draw_volumetric_fog(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);
void draw_auto_exposure(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);
void draw_tone_mapping(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);
void draw_ibl(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);
void draw_dithering(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);

} // namespace omega_editor::icons

#endif // OMEGA_EDITOR_UI_ICONS_HPP
