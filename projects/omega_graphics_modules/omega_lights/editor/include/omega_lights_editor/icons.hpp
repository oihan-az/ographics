#ifndef OMEGA_LIGHTS_EDITOR_ICONS_HPP
#define OMEGA_LIGHTS_EDITOR_ICONS_HPP

#include <imgui.h>

namespace omega_editor::icons
{

void draw_directional_light(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);
void draw_spot_light(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);
void draw_point_light(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);

} // namespace omega_editor::icons

#endif // OMEGA_LIGHTS_EDITOR_ICONS_HPP
