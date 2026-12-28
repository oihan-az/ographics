#ifndef OMEGA_EDITOR_INSPECTORS_CAMERA_ICONS_HPP
#define OMEGA_EDITOR_INSPECTORS_CAMERA_ICONS_HPP

#include <imgui.h>

namespace omega_editor::icons
{

void draw_navigation(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);
void draw_keyboard(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);

} // namespace omega_editor::icons

#endif // OMEGA_EDITOR_INSPECTORS_CAMERA_ICONS_HPP
