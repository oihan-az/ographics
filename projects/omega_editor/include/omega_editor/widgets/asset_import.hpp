#ifndef OMEGA_EDITOR_ASSET_IMPORT_HPP
#define OMEGA_EDITOR_ASSET_IMPORT_HPP

#include <omega/assets/asset_file_importer.hpp>

#include <imgui.h>

#include <string>

namespace omega_editor::widgets
{

inline void render_asset_import_hint(omega::AssetFileType type)
{
    const auto extensions = omega::AssetFileImporter::supported_extensions(type);

    std::string text = "Drop files to import: ";

    bool first = true;

    for (const auto extension : extensions)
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
