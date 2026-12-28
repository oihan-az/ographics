#ifndef OMEGA_EDITOR_UI_ICONS_HPP
#define OMEGA_EDITOR_UI_ICONS_HPP

#include <imgui.h>

namespace omega_editor::icons
{

using DrawIcon = void (*)(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);

void draw_disclosure(ImDrawList* draw_list, ImVec2 position, float size, bool opened, ImU32 color);
void draw_close(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);
void draw_warning(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);
void draw_reset(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);
void draw_material_asset(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);
void draw_default_component(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);
void draw_model(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);
void draw_atmosphere(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);

} // namespace omega_editor::icons

#endif // OMEGA_EDITOR_UI_ICONS_HPP
