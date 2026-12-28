#ifndef OMEGA_SHADOWS_EDITOR_ICONS_HPP
#define OMEGA_SHADOWS_EDITOR_ICONS_HPP

#include <imgui.h>

namespace omega_editor::icons
{

void draw_directional_shadow(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);
void draw_spot_shadow(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);
void draw_point_shadow(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);
void draw_shadow_caster(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);
void draw_shadow_map_generation(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);

} // namespace omega_editor::icons

#endif // OMEGA_SHADOWS_EDITOR_ICONS_HPP
