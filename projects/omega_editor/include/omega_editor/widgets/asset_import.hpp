#ifndef OMEGA_EDITOR_ASSET_IMPORT_HPP
#define OMEGA_EDITOR_ASSET_IMPORT_HPP

#include <imgui.h>

#include <span>
#include <string>

namespace omega_editor::widgets
{

inline void render_asset_import_hint(std::span<const std::string> extensions)
{
    if (extensions.empty())
        return;

    std::string text = "Drop files to import: ";

    bool first = true;

    for (const auto& extension : extensions)
    {
        if (!first)
            text += ", ";

        text += extension;
        first = false;
    }

    ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));

    ImGui::TextWrapped("%s", text.c_str());

    ImGui::PopStyleColor();
}

} // namespace omega_editor::widgets

#endif // OMEGA_EDITOR_ASSET_IMPORT_HPP
