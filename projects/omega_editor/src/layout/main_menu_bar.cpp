#include <omega_editor/layout/action_icons.hpp>
#include <omega_editor/project/project_icons.hpp>
#include <omega_editor/layout/main_menu_bar.hpp>

#include <omega_editor/icons/icons.hpp>
#include <omega_editor/ui/fonts.hpp>
#include <omega_editor/widgets/bar_separator.hpp>
#include <omega_editor/widgets/icon_menu.hpp>

#include <omega/core/filesystem/path.hpp>

#include <oplatform/window.hpp>

#include <imgui.h>

#include <string>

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

        if (widgets::begin_icon_menu("Project", icons::draw_open_folder, !data.prefab_mode))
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

            if (widgets::icon_menu_item("Save", icons::draw_save))
                result.scene_request = SceneMenuAction::SaveAll;

            ImGui::Separator();

            if (widgets::icon_menu_item("Settings...", icons::draw_settings))
                result.project_request = ProjectMenuRequest{ProjectMenuAction::Settings, {}};

            if (widgets::icon_menu_item("Return to Launcher...", icons::draw_grid))
                result.project_request = ProjectMenuRequest{ProjectMenuAction::ReturnToLauncher, {}};

            ImGui::EndMenu();
        }

        if (widgets::begin_icon_menu("Scene", icons::draw_entity, !data.prefab_mode))
        {
            if (widgets::icon_menu_item("New Scene", icons::draw_plus))
                result.scene_request = SceneMenuAction::NewScene;

            if (widgets::icon_menu_item("Open Scene...", icons::draw_open_folder))
                result.scene_request = SceneMenuAction::OpenScene;

            ImGui::Separator();

            if (widgets::icon_menu_item("Save", icons::draw_save))
                result.scene_request = SceneMenuAction::SaveScene;

            if (widgets::icon_menu_item("Save As...", icons::draw_copy))
                result.scene_request = SceneMenuAction::SaveSceneAs;

            ImGui::EndMenu();
        }

        if (!data.scene_name.empty())
        {
            widgets::bar_separator();
            std::string scene_name(data.scene_name);
            const float max_width = 12.0f * ImGui::GetFontSize();
            const bool truncated = ImGui::CalcTextSize(scene_name.c_str()).x > max_width;
            if (truncated)
            {
                const float ellipsis_width = ImGui::CalcTextSize("...").x;
                while (!scene_name.empty() && ImGui::CalcTextSize(scene_name.c_str()).x + ellipsis_width > max_width)
                {
                    size_t end = scene_name.size() - 1;
                    while (end > 0 && (static_cast<unsigned char>(scene_name[end]) & 0xC0u) == 0x80u)
                        --end;

                    scene_name.resize(end);
                }
                scene_name += "...";
            }

            ImGui::TextDisabled("%s", scene_name.c_str());
            if (truncated)
                ImGui::SetItemTooltip("%.*s", static_cast<int>(data.scene_name.size()), data.scene_name.data());
        }

        // Editor camera shortcut
        if (!data.prefab_mode && render_editor_camera_button(data.editor_camera_selected))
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
