#include <omega_editor/layout/property_section.hpp>

#include <imgui.h>

namespace omega_editor
{

bool begin_property_section(const char* id)
{
    constexpr float rounding = 5.0f;
    constexpr float border_size = 1.0f;
    constexpr float padding = 8.0f;
    constexpr float background_blend = 0.35f;

    const ImVec4 window_bg = ImGui::GetStyleColorVec4(ImGuiCol_WindowBg);
    const ImVec4 frame_bg = ImGui::GetStyleColorVec4(ImGuiCol_FrameBg);

    const ImVec4 section_bg{window_bg.x + (frame_bg.x - window_bg.x) * background_blend,
                            window_bg.y + (frame_bg.y - window_bg.y) * background_blend,
                            window_bg.z + (frame_bg.z - window_bg.z) * background_blend, 1.0f};

    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, rounding);
    ImGui::PushStyleVar(ImGuiStyleVar_ChildBorderSize, border_size);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(padding, padding));

    ImGui::PushStyleColor(ImGuiCol_ChildBg, section_bg);

    constexpr ImGuiChildFlags child_flags =
        ImGuiChildFlags_Borders | ImGuiChildFlags_AutoResizeY | ImGuiChildFlags_AlwaysUseWindowPadding;

    const bool visible = ImGui::BeginChild(id, ImVec2(0.0f, 0.0f), child_flags,
                                           ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);

    ImGui::PopStyleColor();
    ImGui::PopStyleVar(3);

    return visible;
}

void end_property_section()
{
    ImGui::EndChild();

    constexpr float spacing = 4.0f;

    ImGui::Dummy(ImVec2(0.0f, spacing));
}

} // namespace omega_editor
