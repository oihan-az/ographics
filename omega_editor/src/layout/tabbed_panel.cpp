#include <omega_editor/layout/tabbed_panel.hpp>
#include <omega_editor/layout/panel_content.hpp>
#include <omega_editor/ui/fonts.hpp>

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

void TabbedPanel::record_file_drop_target(PanelContent& content)
{
    const ImVec2 position = ImGui::GetCursorScreenPos();
    const ImVec2 size = ImGui::GetContentRegionAvail();
    const ImVec2 viewport_origin = ImGui::GetMainViewport()->Pos;

    m_file_drop_bounds = {position.x - viewport_origin.x, position.y - viewport_origin.y, std::max(0.0f, size.x), std::max(0.0f, size.y)};
    m_file_drop_content = &content;
}

PanelContent* TabbedPanel::file_drop_target(double x, double y) const
{
    if (!m_file_drop_content)
        return nullptr;

    const auto& bounds = m_file_drop_bounds;
    const bool inside = x >= bounds.x && y >= bounds.y && x < bounds.x + bounds.width && y < bounds.y + bounds.height;
    return inside ? m_file_drop_content : nullptr;
}

void TabbedPanel::clear_file_drop_target()
{
    m_file_drop_content = nullptr;

    m_file_drop_bounds = {};
}

void TabbedPanel::render_content()
{
    clear_file_drop_target();

    const Fonts::ScopedFont font(Fonts::medium());

    if (!ImGui::BeginTabBar("##PanelTabs"))
        return;

    const PanelContent* requested = std::exchange(m_requested_content, nullptr);

    const PanelContent* selected = m_selected_content;
    m_selected_content = nullptr;

    for (PanelContent* content : m_contents)
    {
        const ImGuiTabItemFlags flags = requested == content ? ImGuiTabItemFlags_SetSelected : ImGuiTabItemFlags_None;

        bool opened = false;

        {
            const Fonts::ScopedFont tab_font(selected == content ? Fonts::semibold() : Fonts::medium());

            opened = ImGui::BeginTabItem(content->title(), nullptr, flags);
        }

        if (opened)
        {
            m_selected_content = content;

            record_file_drop_target(*content);

            {
                const Fonts::ScopedFont content_font(Fonts::regular());

                content->render();
            }

            ImGui::EndTabItem();
        }
    }

    ImGui::EndTabBar();
}

} // namespace omega_editor