#include <omega_editor/layout/main_menu_bar.hpp>

#include <omega_editor/icons/icons.hpp>
#include <omega_editor/ui/fonts.hpp>
#include <omega_editor/widgets/bar_separator.hpp>

#include <oplatform/window.hpp>

#include <imgui.h>

namespace
{

using namespace omega_editor;

void render_branding()
{
    const float icon_size = ImGui::GetFrameHeight();

    ImGui::Dummy(ImVec2(icon_size, icon_size));

    icons::draw_omega(ImGui::GetWindowDrawList(), ImGui::GetItemRectMin(), icon_size);

    ImGui::SameLine();

    {
        const fonts::ScopedFont font(fonts::semibold());

        ImGui::TextUnformatted("Omega Engine");
    }
}

bool render_editor_camera_button(bool selected)
{
    const fonts::ScopedFont font(fonts::medium());

    const ImGuiStyle& style = ImGui::GetStyle();

    const float height = ImGui::GetFrameHeight();

    const float icon_size = ImGui::GetTextLineHeight();

    const char* label = "Editor Camera";

    const float width =
        style.FramePadding.x * 2.0f + icon_size + style.ItemInnerSpacing.x + ImGui::CalcTextSize(label).x;

    ImGui::PushStyleColor(ImGuiCol_Button,
                          selected ? ImGui::GetStyleColorVec4(ImGuiCol_Header) : ImVec4(0.0f, 0.0f, 0.0f, 0.0f));

    const bool clicked = ImGui::Button("##InspectEditorCamera", ImVec2(width, height));

    ImGui::PopStyleColor();

    if (ImGui::IsItemVisible())
    {
        const ImVec2 min = ImGui::GetItemRectMin();
        const ImVec2 max = ImGui::GetItemRectMax();

        const float center_y = (min.y + max.y) * 0.5f;

        ImDrawList* draw = ImGui::GetWindowDrawList();

        const float x = min.x + style.FramePadding.x;

        const ImU32 color =
            ImGui::GetColorU32(selected || ImGui::IsItemHovered() ? ImGuiCol_Text : ImGuiCol_TextDisabled);

        icons::draw_camera(draw, ImVec2(x, center_y - icon_size * 0.5f), icon_size, color);

        draw->AddText(ImVec2(x + icon_size + style.ItemInnerSpacing.x, center_y - ImGui::GetTextLineHeight() * 0.5f),
                      color, label);
    }

    ImGui::SetItemTooltip("Inspect editor camera");

    return clicked;
}

} // namespace

namespace omega_editor
{

MainMenuBarResult MainMenuBar::render(oplatform::Window& window, const MainMenuBarData& data) const
{
    MainMenuBarResult result;

    const ImGuiStyle& style = ImGui::GetStyle();

    // Local menu bar style
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(style.FramePadding.x, 8.0f));

    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);

    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);

    ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 0.0f);

    if (ImGui::BeginMainMenuBar())
    {
        result.height = ImGui::GetWindowSize().y;

        // Branding
        render_branding();

        widgets::bar_separator();

        // Editor camera shortcut
        if (render_editor_camera_button(data.editor_camera_selected))
            result.action = MainMenuBarAction::InspectEditorCamera;

        // Native window controls
        m_title_bar.render_window_controls(window);

        ImGui::EndMainMenuBar();
    }
    else
    {
        window.set_title_bar_regions({});
    }

    ImGui::PopStyleVar(4);

    return result;
}

} // namespace omega_editor
