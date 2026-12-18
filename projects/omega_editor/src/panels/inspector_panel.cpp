#include <omega_editor/panels/inspector_panel.hpp>
#include <omega_editor/ui/fonts.hpp>

#include <imgui.h>

#include <algorithm>

namespace omega_editor
{

InspectorPanel::InspectorPanel(const EditorSelection& selection, const InspectorRegistry& inspectors)
    : m_selection(selection), m_dispatcher(inspectors)
{
}

const char* InspectorPanel::title() const
{
    return "Inspector";
}

void InspectorPanel::render()
{
    if (!m_dispatcher.render(m_selection.get()))
        render_empty_state();
}

void InspectorPanel::render_empty_state() const
{
    const fonts::ScopedFont font(fonts::medium());

    const char* message = "No object selected";

    const ImVec2 available = ImGui::GetContentRegionAvail();
    const ImVec2 text_size = ImGui::CalcTextSize(message);
    const ImVec2 cursor = ImGui::GetCursorPos();

    ImGui::SetCursorPos(ImVec2(cursor.x + std::max(0.0f, (available.x - text_size.x) * 0.5f),
                               cursor.y + std::max(0.0f, (available.y - text_size.y) * 0.5f)));

    ImGui::TextDisabled("%s", message);
}

} // namespace omega_editor
