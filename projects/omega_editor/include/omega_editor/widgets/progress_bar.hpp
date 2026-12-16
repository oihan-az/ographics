#ifndef OMEGA_EDITOR_PROGRESS_BAR_HPP
#define OMEGA_EDITOR_PROGRESS_BAR_HPP

#include <imgui.h>

namespace omega_editor::widgets
{

inline void progress_bar(float fraction, const ImVec4& color, const ImVec2& size = ImVec2(-1.0f, 0.0f),
                         const char* overlay = nullptr)
{
    ImGui::PushStyleColor(ImGuiCol_PlotHistogram, color);

    ImGui::ProgressBar(fraction, size, overlay);

    ImGui::PopStyleColor();
}

} // namespace omega_editor::widgets

#endif // OMEGA_EDITOR_PROGRESS_BAR_HPP
