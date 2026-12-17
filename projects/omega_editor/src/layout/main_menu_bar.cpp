#include <omega_editor/layout/main_menu_bar.hpp>

#include <omega_editor/icons/icons.hpp>
#include <omega_editor/ui/fonts.hpp>
#include <omega_editor/widgets/bar_separator.hpp>
#include <omega_editor/widgets/icon_menu.hpp>

#include <omega/core/filesystem/path.hpp>

#include <oplatform/window.hpp>

#include <imgui.h>

namespace
{

using namespace omega_editor;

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

    const ScopedTitleBar bar;

    if (bar.is_open())
    {
        result.height = ImGui::GetWindowSize().y;

        // Branding
        m_title_bar.render_branding("Omega Engine");

        widgets::bar_separator();

        if (widgets::begin_icon_menu("Project", icons::draw_open_folder))
        {
            if (widgets::icon_menu_item("New Project...", icons::draw_plus))
                result.project_request = ProjectMenuRequest{ProjectMenuAction::NewProject, {}};

            if (widgets::icon_menu_item("Open Project...", icons::draw_open_folder))
                result.project_request = ProjectMenuRequest{ProjectMenuAction::OpenProject, {}};

            if (widgets::begin_icon_menu("Open Recent", icons::draw_history, !data.recent_projects.empty()))
            {
                for (const bool pinned : {true, false})
                {
                    for (const auto& project : data.recent_projects)
                    {
                        if (project.pinned != pinned)
                            continue;

                        const auto path = omega::path_to_utf8(project.manifest_path);
                        ImGui::PushID(path.c_str());

                        const bool current = project.manifest_path == data.active_project;
                        const auto icon = pinned ? icons::draw_pin_filled : icons::draw_open_folder;
                        if (widgets::icon_menu_item(project.name.c_str(), icon, !current))
                            result.project_request =
                                ProjectMenuRequest{ProjectMenuAction::OpenRecentProject, project.manifest_path};

                        if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled | ImGuiHoveredFlags_DelayShort))
                            ImGui::SetTooltip("%s", path.c_str());

                        ImGui::PopID();
                    }
                }

                ImGui::EndMenu();
            }

            ImGui::Separator();

            if (widgets::icon_menu_item("Return to Launcher...", icons::draw_grid))
                result.project_request = ProjectMenuRequest{ProjectMenuAction::ReturnToLauncher, {}};

            ImGui::EndMenu();
        }

        // Editor camera shortcut
        if (render_editor_camera_button(data.editor_camera_selected))
            result.action = MainMenuBarAction::InspectEditorCamera;

        // Native window controls
        m_title_bar.render_window_controls(window);
    }
    else
    {
        window.set_title_bar_regions({});
    }

    return result;
}

} // namespace omega_editor
