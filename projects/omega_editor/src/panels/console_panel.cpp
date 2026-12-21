#include <omega_editor/panels/console_panel.hpp>

#include <omega_editor/ui/semantic_colors.hpp>
#include <omega_editor/widgets/icon_button.hpp>

#include <imgui.h>

#include <algorithm>

#include <limits>

namespace omega_editor
{

namespace
{

ImVec4 line_color(ConsoleSeverity severity)
{
    switch (severity)
    {
    case ConsoleSeverity::Debug:
        return ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled);
    case ConsoleSeverity::Info:
        return semantic_colors::information;
    case ConsoleSeverity::Warning:
        return semantic_colors::warning;
    case ConsoleSeverity::Error:
        return semantic_colors::error;
    case ConsoleSeverity::Message:
        return ImGui::GetStyleColorVec4(ImGuiCol_Text);
    }
    return ImGui::GetStyleColorVec4(ImGuiCol_Text);
}

} // namespace

ConsolePanel::ConsolePanel(ConsoleLog& log) : m_log(log) {}

const char* ConsolePanel::title() const
{
    return "Console";
}

void ConsolePanel::render()
{
    const float button_size = ImGui::GetFrameHeight();
    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + std::max(0.0f, ImGui::GetContentRegionAvail().x - button_size));
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
    if (widgets::reset_button("##ClearConsole", "Clear console"))
        m_log.clear();
    ImGui::PopStyleColor();
    const bool updated = m_log.update_snapshot(m_lines, m_revision);

    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_ChildBorderSize, 1.0f);
    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImGui::GetStyleColorVec4(ImGuiCol_FrameBg));
    if (ImGui::BeginChild("##ConsoleMessages", ImVec2(0, 0), ImGuiChildFlags_Borders,
                          ImGuiWindowFlags_HorizontalScrollbar))
    {
        const bool at_bottom = ImGui::GetScrollY() >= ImGui::GetScrollMaxY();
        if (m_lines.empty())
            ImGui::TextDisabled("No messages");

        ImGuiListClipper clipper;
        clipper.Begin(static_cast<int>(m_lines.size()), ImGui::GetTextLineHeightWithSpacing());
        while (clipper.Step())
        {
            for (int i = clipper.DisplayStart; i < clipper.DisplayEnd; ++i)
            {
                const auto& line = m_lines[i];
                ImGui::PushStyleColor(ImGuiCol_Text, line_color(line.severity));
                ImGui::TextUnformatted(line.text.empty() ? " " : line.text.c_str());
                ImGui::PopStyleColor();
            }
        }

        if (updated && at_bottom)
            ImGui::SetScrollY(std::numeric_limits<float>::max());
    }
    ImGui::EndChild();
    ImGui::PopStyleColor();
    ImGui::PopStyleVar(2);
}

} // namespace omega_editor
