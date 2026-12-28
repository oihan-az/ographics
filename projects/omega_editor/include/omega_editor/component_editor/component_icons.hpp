#ifndef OMEGA_EDITOR_COMPONENT_EDITOR_COMPONENT_ICONS_HPP
#define OMEGA_EDITOR_COMPONENT_EDITOR_COMPONENT_ICONS_HPP

#include <imgui.h>

namespace omega_editor::icons
{

void draw_perspective_camera(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);
void draw_orthographic_camera(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);
void draw_transform(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);

} // namespace omega_editor::icons

#endif // OMEGA_EDITOR_COMPONENT_EDITOR_COMPONENT_ICONS_HPP
