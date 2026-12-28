#ifndef OMEGA_EDITOR_PROJECT_PROJECT_ICONS_HPP
#define OMEGA_EDITOR_PROJECT_PROJECT_ICONS_HPP

#include <imgui.h>

namespace omega_editor::icons
{

void draw_pipeline(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);
void draw_module(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);
void draw_lock(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);
void draw_pin(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);
void draw_pin_filled(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);

} // namespace omega_editor::icons

#endif // OMEGA_EDITOR_PROJECT_PROJECT_ICONS_HPP
