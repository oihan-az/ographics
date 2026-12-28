#ifndef OMEGA_EDITOR_LAYOUT_ACTION_ICONS_HPP
#define OMEGA_EDITOR_LAYOUT_ACTION_ICONS_HPP

#include <imgui.h>

namespace omega_editor::icons
{

void draw_plus(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);
void draw_rename(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);
void draw_delete(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);
void draw_delete_hierarchy(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);
void draw_grid(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);
void draw_settings(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);
void draw_history(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);
void draw_open_folder(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);
void draw_copy(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);
void draw_save(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);
void draw_camera(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);
void draw_entity(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);
void draw_prefab(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);

} // namespace omega_editor::icons

#endif // OMEGA_EDITOR_LAYOUT_ACTION_ICONS_HPP
