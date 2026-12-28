#ifndef OMEGA_EDITOR_WIDGETS_ASSET_ICONS_HPP
#define OMEGA_EDITOR_WIDGETS_ASSET_ICONS_HPP

#include <imgui.h>

namespace omega_editor::icons
{

void draw_mesh_asset(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);
void draw_texture_asset(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);
void draw_info(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);
void draw_list(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);

} // namespace omega_editor::icons

#endif // OMEGA_EDITOR_WIDGETS_ASSET_ICONS_HPP
