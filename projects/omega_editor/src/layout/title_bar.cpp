#include <omega_editor/layout/window_icons.hpp>
#include <omega_editor/icons/icons.hpp>
#include <omega_editor/layout/title_bar.hpp>
#include <omega_editor/ui/fonts.hpp>

#include <oplatform/window.hpp>

#include <imgui.h>

#include <algorithm>
#include <cmath>

namespace
{

using namespace omega_editor;

void draw_native_window_button(const ImVec2& position, const ImVec2& size, icons::DrawIcon icon,
                               oplatform::TitleBarButtonState state)
{
    ImDrawList* draw = ImGui::GetWindowDrawList();
    const ImVec2 max{position.x + size.x, position.y + size.y};

    // Background
    switch (state)
    {
    case oplatform::TitleBarButtonState::Normal:
        break;

    case oplatform::TitleBarButtonState::Hovered:
    {
        draw->AddRectFilled(position, max, ImGui::GetColorU32(ImGuiCol_ButtonHovered));

        break;
    }

    case oplatform::TitleBarButtonState::Pressed:
    {
        draw->AddRectFilled(position, max, ImGui::GetColorU32(ImGuiCol_ButtonActive));

        break;
    }
    }

    // Centered icon
    const float icon_size = ImGui::GetTextLineHeight();
    const ImVec2 icon_position{position.x + (size.x - icon_size) * 0.5f, position.y + (size.y - icon_size) * 0.5f};
    const ImU32 color =
        ImGui::GetColorU32(state == oplatform::TitleBarButtonState::Normal ? ImGuiCol_TextDisabled : ImGuiCol_Text);
    icon(draw, icon_position, icon_size, color);
}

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

ScopedTitleBar::ScopedTitleBar()
{
    const ImGuiStyle& style = ImGui::GetStyle();

    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(style.FramePadding.x, 8.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 0.0f);

    m_open = ImGui::BeginMainMenuBar();
}

ScopedTitleBar::~ScopedTitleBar()
{
    if (m_open)
        ImGui::EndMainMenuBar();

    ImGui::PopStyleVar(4);
}

float TitleBar::render(oplatform::Window& window, const char* title, bool maximizable) const
{
    if (!window.has_custom_title_bar())
        return 0.0f;

    const ScopedTitleBar bar;

    if (!bar.is_open())
    {
        window.set_title_bar_regions({});
        return 0.0f;
    }

    render_branding(title);
    render_window_controls(window, maximizable);

    return ImGui::GetWindowSize().y;
}

void TitleBar::render_branding(const char* title) const
{
    const float icon_size = ImGui::GetFrameHeight();

    ImGui::Dummy(ImVec2(icon_size, icon_size));
    icons::draw_omega(ImGui::GetWindowDrawList(), ImGui::GetItemRectMin(), icon_size);

    ImGui::SameLine();

    const fonts::ScopedFont font(fonts::semibold());
    ImGui::TextUnformatted(title);
}

void TitleBar::render_window_controls(oplatform::Window& window, bool maximizable) const
{
    if (!window.has_custom_title_bar())
        return;

    const ImGuiStyle& style = ImGui::GetStyle();
    const ImGuiViewport* viewport = ImGui::GetMainViewport();

    const ImVec2 bar_position = ImGui::GetWindowPos();
    const ImVec2 bar_size = ImGui::GetWindowSize();

    const float button_height = bar_size.y;
    const float button_width = std::round(button_height * 1.6f);
    const ImVec2 button_size{button_width, button_height};

    // Current position after the left-aligned menu content
    ImGui::SameLine();

    const ImVec2 cursor = ImGui::GetCursorScreenPos();

    // Window control positions
    const float controls_x = bar_position.x + bar_size.x - button_width * (maximizable ? 3.0f : 2.0f);
    const ImVec2 minimize_position{controls_x, bar_position.y};
    const ImVec2 close_position{bar_position.x + bar_size.x - button_width, bar_position.y};
    const ImVec2 maximize_position{close_position.x - button_width, bar_position.y};

    // Draggable region
    const float drag_start = cursor.x;
    const float drag_end = controls_x - style.ItemSpacing.x;

    // Publish native title bar regions
    oplatform::TitleBarRegions regions{};
    regions.drag = {.x = drag_start - viewport->Pos.x,
                    .y = bar_position.y - viewport->Pos.y,
                    .width = std::max(0.0f, drag_end - drag_start),
                    .height = bar_size.y};

    if (maximizable)
    {
        regions.maximize = {.x = maximize_position.x - viewport->Pos.x,
                            .y = maximize_position.y - viewport->Pos.y,
                            .width = button_width,
                            .height = button_height};
    }

    window.set_title_bar_regions(regions);

    // Minimize
    ImGui::SetCursorScreenPos(minimize_position);

    if (window_button("##MinimizeWindow", button_size, icons::draw_minimize, "Minimize"))
    {
        window.minimize();
    }

    // Native maximize / restore button
    if (maximizable)
    {
        const bool maximized = window.is_maximized();

        draw_native_window_button(maximize_position, button_size,
                                  maximized ? icons::draw_restore : icons::draw_maximize,
                                  window.title_bar_maximize_button_state());
    }

    // Close
    ImGui::SetCursorScreenPos(close_position);

    if (window_button("##CloseWindow", button_size, icons::draw_close, "Close", true))
    {
        window.request_close();
    }
}

} // namespace omega_editor
