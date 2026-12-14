#include <omega_editor/icons/icons.hpp>
#include <omega_editor/layout/title_bar.hpp>

#include <oplatform/window.hpp>

#include <imgui.h>

#include <algorithm>

namespace
{

using namespace omega_editor;

bool window_button(const char* id, const ImVec2& size, icons::DrawIcon icon, const char* tooltip,
                   bool close_button = false)
{
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 0.0f);

    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));

    if (close_button)
    {
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.78f, 0.16f, 0.20f, 1.0f));

        ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.65f, 0.12f, 0.16f, 1.0f));
    }

    const bool clicked = ImGui::Button(id, size);

    if (ImGui::IsItemVisible())
    {
        const ImVec2 min = ImGui::GetItemRectMin();
        const ImVec2 max = ImGui::GetItemRectMax();

        const float icon_size = ImGui::GetTextLineHeight();

        const ImVec2 position{(min.x + max.x - icon_size) * 0.5f, (min.y + max.y - icon_size) * 0.5f};

        const ImU32 color = ImGui::GetColorU32(ImGui::IsItemHovered() ? ImGuiCol_Text : ImGuiCol_TextDisabled);

        icon(ImGui::GetWindowDrawList(), position, icon_size, color);
    }

    ImGui::SetItemTooltip("%s", tooltip);

    ImGui::PopStyleColor(close_button ? 3 : 1);
    ImGui::PopStyleVar();

    return clicked;
}

} // namespace

namespace omega_editor
{

void TitleBar::render_window_controls(oplatform::Window& window) const
{
    if (!window.has_custom_title_bar())
        return;

    const ImGuiStyle& style = ImGui::GetStyle();

    const ImGuiViewport* viewport = ImGui::GetMainViewport();

    const ImVec2 bar_position = ImGui::GetWindowPos();

    const ImVec2 bar_size = ImGui::GetWindowSize();

    const float button_height = ImGui::GetFrameHeight();

    const float button_width = button_height * 1.6f;

    const ImVec2 button_size{button_width, button_height};

    // Current position after the left-aligned menu content
    ImGui::SameLine();

    const ImVec2 cursor = ImGui::GetCursorScreenPos();

    const float right_padding = std::max(style.DisplaySafeAreaPadding.x, style.FramePadding.x);

    const float controls_x = bar_position.x + bar_size.x - right_padding - button_width * 3.0f;

    // Publish the empty space between the menu content
    // and the window controls as the native drag region
    const float drag_start = cursor.x + style.ItemSpacing.x;

    const float drag_end = controls_x - style.ItemSpacing.x;

    window.set_title_bar_drag_region({.x = drag_start - viewport->Pos.x,
                                      .y = bar_position.y - viewport->Pos.y,
                                      .width = std::max(0.0f, drag_end - drag_start),
                                      .height = bar_size.y});

    // Minimize
    ImGui::SetCursorScreenPos(ImVec2(controls_x, cursor.y));

    if (window_button("##MinimizeWindow", button_size, icons::draw_minimize, "Minimize"))
    {
        window.minimize();
    }

    // Maximize / Restore
    const bool maximized = window.is_maximized();

    ImGui::SetCursorScreenPos(ImVec2(controls_x + button_width, cursor.y));

    if (window_button("##MaximizeWindow", button_size, maximized ? icons::draw_restore : icons::draw_maximize,
                      maximized ? "Restore" : "Maximize"))
    {
        if (maximized)
            window.restore();
        else
            window.maximize();
    }

    // Close
    ImGui::SetCursorScreenPos(ImVec2(controls_x + button_width * 2.0f, cursor.y));

    if (window_button("##CloseWindow", button_size, icons::draw_close, "Close", true))
    {
        window.request_close();
    }
}

} // namespace omega_editor