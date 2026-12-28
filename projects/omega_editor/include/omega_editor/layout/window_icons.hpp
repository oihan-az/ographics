#ifndef OMEGA_EDITOR_LAYOUT_WINDOW_ICONS_HPP
#define OMEGA_EDITOR_LAYOUT_WINDOW_ICONS_HPP

#include <imgui.h>

namespace omega_editor::icons
{

void draw_omega(ImDrawList* draw_list, ImVec2 position, float size);
void draw_minimize(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);
void draw_maximize(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);
void draw_restore(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);

} // namespace omega_editor::icons

#endif // OMEGA_EDITOR_LAYOUT_WINDOW_ICONS_HPP
