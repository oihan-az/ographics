#include <omega_editor/layout/tabbed_panel.hpp>
#include <omega_editor/layout/panel_content.hpp>

#include <imgui.h>

#include <algorithm>
#include <utility>

namespace omega_editor
{

TabbedPanel::TabbedPanel(PanelSlot& slot, std::string title) : Panel(slot, std::move(title)) {}

void TabbedPanel::add_content(PanelContent& content)
{
    if (std::find(m_contents.begin(), m_contents.end(), &content) != m_contents.end())
        return;

    m_contents.push_back(&content);
}

void TabbedPanel::select_content(const PanelContent& content)
{
    m_requested_content = &content;
}

void TabbedPanel::render_content()
{
    if (!ImGui::BeginTabBar("##PanelTabs"))
        return;

    const PanelContent* requested = std::exchange(m_requested_content, nullptr);
    for (PanelContent* content : m_contents)
    {
        const ImGuiTabItemFlags flags = requested == content ? ImGuiTabItemFlags_SetSelected : ImGuiTabItemFlags_None;
        if (ImGui::BeginTabItem(content->title(), nullptr, flags))
        {
            content->render();

            ImGui::EndTabItem();
        }
    }

    ImGui::EndTabBar();
}

} // namespace omega_editor