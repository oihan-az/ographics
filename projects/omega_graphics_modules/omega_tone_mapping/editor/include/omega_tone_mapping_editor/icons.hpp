#ifndef OMEGA_TONE_MAPPING_EDITOR_ICONS_HPP
#define OMEGA_TONE_MAPPING_EDITOR_ICONS_HPP

#include <imgui.h>

namespace omega_editor::icons
{

void draw_auto_exposure(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);
void draw_tone_mapping(ImDrawList* draw_list, ImVec2 position, float size, ImU32 color);

} // namespace omega_editor::icons

#endif // OMEGA_TONE_MAPPING_EDITOR_ICONS_HPP
