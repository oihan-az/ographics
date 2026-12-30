#include <omega_editor/layout/action_icons.hpp>
#include <omega_editor/layout/window_icons.hpp>
#include <omega_editor/project/project_icons.hpp>
#include <omega_editor/startup/project_launcher.hpp>

#include <omega/core/filesystem/path.hpp>

#include <omega_editor/icons/icons.hpp>
#include <omega_editor/ui/fonts.hpp>
#include <omega_editor/ui/semantic_colors.hpp>
#include <omega_editor/widgets/centered_modal.hpp>
#include <omega_editor/widgets/icon_button.hpp>
#include <omega_editor/widgets/primary_button.hpp>
#include <omega_editor/widgets/search_bar.hpp>

#include <imgui.h>
#include <imgui_stdlib.h>

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cstdio>
#include <stdexcept>
#include <string_view>
#include <system_error>
#include <utility>

namespace omega_editor
{

namespace
{

// Reserve a row for the modal buttons regardless of the form contents
float dialog_fields_height()
{
    return std::max(1.0f, ImGui::GetContentRegionAvail().y - ImGui::GetFrameHeightWithSpacing());
}

void align_dialog_buttons(float button_width)
{
    const float width = 2.0f * button_width + ImGui::GetStyle().ItemSpacing.x;

    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + std::max(0.0f, ImGui::GetContentRegionAvail().x - width));
}

bool matches_search(std::string_view text, std::string_view query)
{
    if (query.empty())
        return true;

    const auto iterator =
        std::search(text.begin(), text.end(), query.begin(), query.end(),
                    [](unsigned char left, unsigned char right) { return std::tolower(left) == std::tolower(right); });

    return iterator != text.end();
}

std::string opened_date(std::chrono::sys_seconds time)
{
    const std::chrono::year_month_day date{std::chrono::floor<std::chrono::days>(time)};

    char buffer[32]{};
    std::snprintf(buffer, sizeof(buffer), "%04d-%02u-%02u", static_cast<int>(date.year()),
                  static_cast<unsigned int>(date.month()), static_cast<unsigned int>(date.day()));

    return buffer;
}

void error_text(const std::string& error)
{
    if (error.empty())
        return;

    ImGui::PushStyleColor(ImGuiCol_Text, semantic_colors::error);
    ImGui::TextWrapped("%s", error.c_str());
    ImGui::PopStyleColor();
}

void heading(const char* label, float size)
{
    const fonts::ScopedFont font(fonts::semibold(), size);
    ImGui::TextUnformatted(label);
}

} // namespace

ProjectLauncher::ProjectLauncher(const std::filesystem::path& default_directory, const RecentProjects& projects,
                                 const SceneTemplateRegistry& templates, std::span<const EditorModule> catalog)
    : m_templates(templates), m_catalog(catalog), m_create_location(omega::path_to_utf8(default_directory))
{
    select_template(templates.default_template().desc.key);
    refresh_projects(projects);
}

void ProjectLauncher::refresh_projects(const RecentProjects& projects)
{
    m_available_projects.clear();

    for (const auto& project : projects.entries())
    {
        std::error_code error;
        const bool available = std::filesystem::is_regular_file(project.manifest_path, error);
        m_available_projects.emplace(project.manifest_path, available);
    }
}

void ProjectLauncher::render(EditorSettings& settings, RecentProjects& projects, bool native_dialogs,
                             float title_bar_height)
{
    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(ImVec2(viewport->Pos.x, viewport->Pos.y + title_bar_height));
    ImGui::SetNextWindowSize(ImVec2(viewport->Size.x, std::max(1.0f, viewport->Size.y - title_bar_height)));

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(24.0f, 20.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(10.0f, 10.0f));

    constexpr auto flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings;

    if (ImGui::Begin("##ProjectLauncher", nullptr, flags))
        render_contents(settings, projects, native_dialogs, title_bar_height <= 0.0f);

    ImGui::End();
    ImGui::PopStyleVar(2);
}

bool ProjectLauncher::render_editor_dialog(const ProjectMenuRequest& menu, bool native_dialogs, bool opening)
{
    const char* title = nullptr;
    switch (menu.action)
    {
    case ProjectMenuAction::Settings:
        return false;
    case ProjectMenuAction::NewProject:
        title = "New Project";
        break;
    case ProjectMenuAction::OpenProject:
        title = "Open Project";
        break;
    case ProjectMenuAction::OpenRecentProject:
        title = "Open Recent Project?";
        break;
    case ProjectMenuAction::ReturnToLauncher:
        title = "Return to Launcher?";
        break;
    }

    if (opening)
    {
        if (menu.action == ProjectMenuAction::NewProject)
            select_template(m_templates.default_template().desc.key);
        ImGui::OpenPopup(title);
    }

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(24.0f, 20.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(10.0f, 10.0f));

    switch (menu.action)
    {
    case ProjectMenuAction::Settings:
        break;
    case ProjectMenuAction::NewProject:
        render_create_dialog(native_dialogs, true);
        break;
    case ProjectMenuAction::OpenProject:
        render_open_dialog(native_dialogs, true);
        break;
    case ProjectMenuAction::OpenRecentProject:
    case ProjectMenuAction::ReturnToLauncher:
        render_switch_confirmation(menu, title);
        break;
    }

    ImGui::PopStyleVar(2);

    return ImGui::IsPopupOpen(title);
}

void ProjectLauncher::render_switch_confirmation(const ProjectMenuRequest& menu, const char* title)
{
    const bool to_launcher = menu.action == ProjectMenuAction::ReturnToLauncher;
    const float line = ImGui::GetTextLineHeight();
    const float height = to_launcher && m_error.empty() ? 2.0f * ImGui::GetFrameHeight() + 3.0f * line + 84.0f : 240.0f;
    if (!widgets::begin_centered_modal(title, ImVec2(460.0f, height)))
        return;

    if (ImGui::BeginChild("##ConfirmFields", ImVec2(0.0f, dialog_fields_height())))
    {
        if (to_launcher)
        {
            {
                const fonts::ScopedFont font(fonts::semibold());
                ImGui::TextWrapped("The current project will close.");
            }

            ImGui::Dummy(ImVec2(line, line));
            icons::draw_warning(ImGui::GetWindowDrawList(), ImGui::GetItemRectMin(), line,
                                ImGui::GetColorU32(semantic_colors::warning));
            ImGui::SameLine();
            ImGui::TextWrapped("Unsaved scene changes will be discarded.");
        }
        else
        {
            const auto path = omega::path_to_utf8(menu.manifest_path);
            ImGui::TextWrapped("%s", path.c_str());
            ImGui::TextWrapped("Unsaved scene changes will be discarded.");
        }
        error_text(m_error);
    }
    ImGui::EndChild();

    float button_width = 100.0f;
    if (to_launcher)
    {
        const auto& style = ImGui::GetStyle();
        const float label_width = std::max(ImGui::CalcTextSize("Return").x, ImGui::CalcTextSize("Cancel").x);
        button_width =
            std::max(button_width, label_width + line + style.ItemInnerSpacing.x + 2.0f * style.FramePadding.x);
    }
    align_dialog_buttons(button_width);
    const ImVec2 button_size(button_width, ImGui::GetFrameHeight());

    bool confirmed = false;
    if (to_launcher)
    {
        ImGui::PushStyleColor(ImGuiCol_Button, ImGui::GetStyleColorVec4(ImGuiCol_Header));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImGui::GetStyleColorVec4(ImGuiCol_HeaderActive));
        confirmed = widgets::icon_text_button("Return", icons::draw_grid, button_size, line);
        ImGui::PopStyleColor(2);
    }
    else
        confirmed = widgets::primary_button("Open", button_size);

    if (confirmed)
    {
        m_error.clear();
        const auto action = to_launcher ? ProjectLauncherAction::ReturnToLauncher : ProjectLauncherAction::OpenProject;
        m_request = ProjectLauncherRequest{action, menu.manifest_path, {}};
    }

    ImGui::SameLine();

    const bool cancelled = to_launcher ? widgets::icon_text_button("Cancel", icons::draw_close, button_size, line)
                                       : ImGui::Button("Cancel", button_size);
    if (cancelled || ImGui::IsKeyPressed(ImGuiKey_Escape, false))
    {
        m_error.clear();
        ImGui::CloseCurrentPopup();
    }

    ImGui::EndPopup();
}

void ProjectLauncher::render_contents(EditorSettings& settings, RecentProjects& projects, bool native_dialogs,
                                      bool show_branding)
{
    if (show_branding)
    {
        constexpr float logo_size = 38.0f;
        ImGui::Dummy(ImVec2(logo_size, logo_size));
        icons::draw_omega(ImGui::GetWindowDrawList(), ImGui::GetItemRectMin(), logo_size);
        ImGui::SameLine();
        heading("Omega Editor", 28.0f);
    }
    else
    {
        heading("Projects", 28.0f);
    }

    constexpr float action_width = 154.0f;
    constexpr float action_height = 38.0f;
    const float spacing = ImGui::GetStyle().ItemSpacing.x;
    const float controls_width = action_width * 2.0f + action_height + spacing * 2.0f;

    ImGui::SameLine();
    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + std::max(0.0f, ImGui::GetContentRegionAvail().x - controls_width));

    if (widgets::icon_text_button("Open Project", icons::draw_open_folder, ImVec2(action_width, action_height)))
    {
        m_error.clear();
        ImGui::OpenPopup("Open Project");
    }

    ImGui::SameLine();

    ImGui::PushStyleColor(ImGuiCol_Button, ImGui::GetStyleColorVec4(ImGuiCol_Header));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImGui::GetStyleColorVec4(ImGuiCol_HeaderActive));

    if (widgets::icon_text_button("New Project", icons::draw_plus, ImVec2(action_width, action_height)))
    {
        m_error.clear();
        select_template(m_templates.default_template().desc.key);
        ImGui::OpenPopup("New Project");
    }

    ImGui::PopStyleColor(2);
    ImGui::SameLine();

    const bool reopen = settings.startup_mode == StartupMode::OpenLastProject;

    if (reopen)
    {
        ImGui::PushStyleColor(ImGuiCol_Button, ImGui::GetStyleColorVec4(ImGuiCol_Header));
        ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_CheckMark));
    }

    const bool toggle_reopen = widgets::icon_button(
        "##ReopenLastProject", icons::draw_history,
        reopen ? "Reopen last project on startup: On" : "Reopen last project on startup: Off", action_height, 20.0f);

    if (reopen)
        ImGui::PopStyleColor(2);

    if (toggle_reopen)
    {
        settings.startup_mode = reopen ? StartupMode::ProjectLauncher : StartupMode::OpenLastProject;
        m_settings_changed = true;
    }

    ImGui::Separator();

    heading("Project Templates", 22.0f);

    if (const auto selected = render_scene_templates(false))
    {
        select_template(*selected);
        m_error.clear();
        ImGui::OpenPopup("New Project");
    }

    heading("Recent Projects", 22.0f);

    ImGui::SameLine();
    const float search_width = std::min(320.0f, ImGui::GetContentRegionAvail().x);
    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + std::max(0.0f, ImGui::GetContentRegionAvail().x - search_width));
    widgets::search_bar("RecentProjects", "Search projects...", m_search, search_width);

    if (!ImGui::IsPopupOpen("New Project") && !ImGui::IsPopupOpen("Open Project"))
        error_text(m_error);

    const float list_height = std::max(80.0f, ImGui::GetContentRegionAvail().y);

    if (ImGui::BeginChild("##RecentProjectsList", ImVec2(0.0f, list_height), ImGuiChildFlags_Borders))
        render_recent_projects(projects);
    ImGui::EndChild();

    render_create_dialog(native_dialogs);
    render_open_dialog(native_dialogs);
}

std::optional<std::string> ProjectLauncher::render_scene_templates(bool selecting)
{
    const auto count = static_cast<int>(m_templates.entries().size());
    const float available = ImGui::GetContentRegionAvail().x;
    const float gap = ImGui::GetStyle().ItemSpacing.x;
    const int columns = std::clamp(static_cast<int>((available + gap) / (200.0f + gap)), 1, std::max(1, count));
    const float column_width = (available - gap * static_cast<float>(columns - 1)) / static_cast<float>(columns);
    const ImVec2 card_size(selecting ? std::max(1.0f, column_width) : std::max(200.0f, column_width), 64.0f);
    const int rows = (count + columns - 1) / columns;
    const float height = static_cast<float>(rows) * (card_size.y + gap);
    const auto flags = ImGuiWindowFlags_None;
    std::optional<std::string> selected;
    constexpr float icon_size = 30.0f;

    if (ImGui::BeginChild("##SceneTemplates", ImVec2(0.0f, height), ImGuiChildFlags_None, flags))
    {
        int index = 0;
        for (const auto& registration : m_templates.entries())
        {
            const auto& scene_template = registration.desc;
            if (index++ % columns != 0)
                ImGui::SameLine();

            ImGui::PushID(scene_template.key.c_str());

            const bool active = selecting && scene_template.key == m_selected_template;

            if (active)
            {
                ImGui::PushStyleColor(ImGuiCol_Button, ImGui::GetStyleColorVec4(ImGuiCol_Header));
                ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImGui::GetStyleColorVec4(ImGuiCol_HeaderActive));
            }

            if (ImGui::Button("##SceneTemplate", card_size) && !active)
                selected = scene_template.key;

            if (active)
                ImGui::PopStyleColor(2);

            if (!selecting)
                ImGui::SetItemTooltip("Create a project from %s", scene_template.name.c_str());

            if (ImGui::IsItemVisible())
            {
                const ImVec2 min = ImGui::GetItemRectMin();
                const ImVec2 max = ImGui::GetItemRectMax();
                auto* draw = ImGui::GetWindowDrawList();

                draw->PushClipRect(min, max, true);

                if (active)
                {
                    draw->AddRect(min, max, ImGui::GetColorU32(ImGuiCol_CheckMark), ImGui::GetStyle().FrameRounding, 0,
                                  1.0f);
                }

                const ImVec2 origin(min.x + 12.0f, min.y + (card_size.y - icon_size) * 0.5f);
                const auto color = ImGui::GetColorU32(ImGuiCol_Text);
                if (scene_template.icon_lines.empty())
                {
                    const auto icon = scene_template.icon == SceneTemplateIcon::Atmosphere ? icons::draw_atmosphere
                                                                                           : icons::draw_model;
                    icon(draw, origin, icon_size, color);
                }
                else
                {
                    const float scale = icon_size / 24.0f;
                    for (const auto& line : scene_template.icon_lines)
                    {
                        draw->AddLine(ImVec2(origin.x + scale * line[0], origin.y + scale * line[1]),
                                      ImVec2(origin.x + scale * line[2], origin.y + scale * line[3]), color, 1.7f);
                    }
                }

                const float text_x = min.x + 12.0f + icon_size + 12.0f;
                {
                    const fonts::ScopedFont font(fonts::semibold());
                    draw->AddText(ImVec2(text_x, min.y + 12.0f), ImGui::GetColorU32(ImGuiCol_Text),
                                  scene_template.name.c_str());
                }

                draw->AddText(ImVec2(text_x, min.y + 34.0f), ImGui::GetColorU32(ImGuiCol_TextDisabled),
                              scene_template.description.c_str());
                draw->PopClipRect();
            }

            ImGui::PopID();
        }
    }

    ImGui::EndChild();

    return selected;
}

void ProjectLauncher::render_recent_projects(RecentProjects& projects)
{
    if (projects.entries().empty())
    {
        ImGui::TextDisabled("No recent projects");
        ImGui::TextUnformatted("Create a project or open an existing .omega file to get started.");
        return;
    }

    std::optional<std::filesystem::path> remove_path;
    std::optional<std::filesystem::path> pin_path;
    bool pin_value = false;
    bool any_visible = false;

    constexpr auto table_flags =
        ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_PadOuterX;

    ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(12.0f, ImGui::GetStyle().CellPadding.y));

    if (ImGui::BeginTable("##ProjectTable", 3, table_flags))
    {
        ImGui::TableSetupColumn("Project", ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableSetupColumn("Last opened", ImGuiTableColumnFlags_WidthFixed, 120.0f);
        constexpr float action_size = 30.0f;
        constexpr float action_spacing = 6.0f;
        constexpr float actions_width = action_size * 4.0f + action_spacing * 3.0f;
        ImGui::TableSetupColumn("Actions", ImGuiTableColumnFlags_WidthFixed, actions_width);
        // Static column labels, not interactive table headers
        ImGui::TableNextRow(ImGuiTableRowFlags_Headers, ImGui::GetFrameHeight());
        for (int column = 0; column < ImGui::TableGetColumnCount(); ++column)
        {
            if (ImGui::TableSetColumnIndex(column))
                ImGui::TextUnformatted(ImGui::TableGetColumnName(column));
        }

        for (const bool pinned : {true, false})
        {
            for (const auto& project : projects.entries())
            {
                if (project.pinned != pinned)
                    continue;

                const auto path = omega::path_to_utf8(project.manifest_path);

                if (!matches_search(project.name, m_search) && !matches_search(path, m_search))
                    continue;

                any_visible = true;
                const bool available = m_available_projects.contains(project.manifest_path) &&
                                       m_available_projects.at(project.manifest_path);

                ImGui::PushID(path.c_str());
                ImGui::TableNextRow(ImGuiTableRowFlags_None, 54.0f);
                ImGui::TableSetColumnIndex(0);

                const float row_height = 46.0f;
                const float width = std::max(1.0f, ImGui::GetContentRegionAvail().x);

                if (ImGui::Selectable("##Project", false, ImGuiSelectableFlags_None, ImVec2(width, row_height)))
                    m_request = ProjectLauncherRequest{ProjectLauncherAction::OpenProject, project.manifest_path, {}};

                ImGui::SetItemTooltip("%s", path.c_str());

                const auto min = ImGui::GetItemRectMin();
                const auto max = ImGui::GetItemRectMax();
                auto* draw = ImGui::GetWindowDrawList();
                draw->PushClipRect(min, max, true);

                // Keep the entire row selectable, including the thumbnail
                const float center_y = (min.y + max.y) * 0.5f;
                const ImVec2 start(min.x + 5.0f, center_y - 22.5f);
                const ImVec2 end(start.x + 80.0f, start.y + 45.0f);
                const float rounding = ImGui::GetStyle().FrameRounding;
                if (ImGui::IsItemVisible())
                {
                    const auto preview = available && m_thumbnail ? m_thumbnail(project.manifest_path) : std::nullopt;
                    if (preview)
                        draw->AddImageRounded(*preview, start, end, ImVec2(0, 0), ImVec2(1, 1),
                                              ImGui::GetColorU32(ImVec4(1, 1, 1, 1)), rounding);
                    else
                    {
                        draw->AddRectFilled(start, end, ImGui::GetColorU32(ImGuiCol_FrameBg), rounding);
                        icons::draw_open_folder(draw, ImVec2(start.x + 30.0f, center_y - 10.0f), 20.0f,
                                                ImGui::GetColorU32(ImGuiCol_TextDisabled));
                    }
                }

                const float text_x = end.x + ImGui::GetStyle().ItemSpacing.x;
                {
                    const fonts::ScopedFont font(fonts::semibold());
                    draw->AddText(ImVec2(text_x, min.y + 2.0f), ImGui::GetColorU32(ImGuiCol_Text),
                                  project.name.c_str());
                }

                const ImU32 secondary = ImGui::GetColorU32(ImGuiCol_TextDisabled);
                draw->AddText(ImVec2(text_x, min.y + 24.0f), secondary, path.c_str());
                draw->PopClipRect();

                ImGui::TableSetColumnIndex(1);
                const auto date = opened_date(project.last_opened);
                ImGui::TextUnformatted(date.c_str());

                if (!available)
                    ImGui::TextColored(semantic_colors::warning, "Missing");

                ImGui::TableSetColumnIndex(2);
                ImGui::SetCursorPosY(ImGui::GetCursorPosY() + (row_height - action_size) * 0.5f);
                ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(action_spacing, ImGui::GetStyle().ItemSpacing.y));

                if (widgets::icon_button("##OpenProject", icons::draw_open_folder, "Open project", action_size, 18.0f))
                    m_request = ProjectLauncherRequest{ProjectLauncherAction::OpenProject, project.manifest_path, {}};

                ImGui::SameLine();

                if (project.pinned)
                    ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_CheckMark));

                if (widgets::icon_button("##PinProject", project.pinned ? icons::draw_pin_filled : icons::draw_pin,
                                         project.pinned ? "Unpin project" : "Pin project", action_size, 18.0f))
                {
                    pin_path = project.manifest_path;
                    pin_value = !project.pinned;
                }

                if (project.pinned)
                    ImGui::PopStyleColor();

                ImGui::SameLine();

                if (widgets::icon_button("##CopyPath", icons::draw_copy, "Copy project path", action_size, 18.0f))
                    ImGui::SetClipboardText(path.c_str());

                ImGui::SameLine();

                if (widgets::icon_button("##RemoveProject", icons::draw_close,
                                         "Remove from recent projects (keeps files)", action_size, 18.0f))
                    remove_path = project.manifest_path;

                ImGui::PopStyleVar();

                ImGui::PopID();
            }
        }

        ImGui::EndTable();
    }

    ImGui::PopStyleVar();

    if (!any_visible)
        ImGui::TextDisabled("No projects match your search");

    // Mutate the registry only after the rows have finished iterating
    if (remove_path && projects.remove(*remove_path))
    {
        m_available_projects.erase(*remove_path);
        m_recent_projects_changed = true;
    }

    if (pin_path && projects.set_pinned(*pin_path, pin_value))
        m_recent_projects_changed = true;
}

void ProjectLauncher::render_create_dialog(bool native_dialogs, bool switching)
{
    if (!widgets::begin_centered_modal("New Project", ImVec2(580.0f, switching ? 540.0f : 500.0f)))
        return;

    constexpr float browse_width = 88.0f;
    constexpr float button_width = 100.0f;

    if (ImGui::BeginChild("##CreateFields", ImVec2(0.0f, dialog_fields_height())))
    {
        if (switching)
            ImGui::TextWrapped("Unsaved scene changes will be discarded.");

        ImGui::TextUnformatted("Project name");
        ImGui::SetNextItemWidth(-1.0f);
        ImGui::InputText("##ProjectName", &m_project_name);

        ImGui::TextUnformatted("Parent directory");
        ImGui::SetNextItemWidth(native_dialogs ? -browse_width - ImGui::GetStyle().ItemSpacing.x : -1.0f);
        ImGui::InputTextWithHint("##Location", "Absolute parent directory", &m_create_location);

        if (native_dialogs)
        {
            ImGui::SameLine();
            if (ImGui::Button("Browse...", ImVec2(browse_width, 0.0f)))
                submit(ProjectLauncherAction::BrowseDirectory, m_create_location);
        }

        ImGui::TextUnformatted("Initial scene");

        if (const auto selected = render_scene_templates(true))
            select_template(*selected);

        ImGui::Spacing();
        draw_module_selection(m_runtime, m_catalog, m_template_locks);
        error_text(m_error);
    }

    ImGui::EndChild();

    align_dialog_buttons(button_width);

    ImGui::BeginDisabled(m_project_name.empty() || m_create_location.empty());
    if (widgets::primary_button("Create", ImVec2(button_width, 0.0f)))
        submit(ProjectLauncherAction::CreateProject, m_create_location, m_project_name);
    ImGui::EndDisabled();

    ImGui::SameLine();
    if (ImGui::Button("Cancel", ImVec2(button_width, 0.0f)) ||
        (switching && ImGui::IsKeyPressed(ImGuiKey_Escape, false)))
    {
        m_error.clear();
        ImGui::CloseCurrentPopup();
    }

    ImGui::EndPopup();
}

void ProjectLauncher::render_open_dialog(bool native_dialogs, bool switching)
{
    if (!widgets::begin_centered_modal("Open Project", ImVec2(500.0f, switching ? 260.0f : 220.0f)))
        return;

    constexpr float browse_width = 88.0f;
    constexpr float button_width = 100.0f;

    if (ImGui::BeginChild("##OpenFields", ImVec2(0.0f, dialog_fields_height())))
    {
        if (switching)
            ImGui::TextWrapped("Unsaved scene changes will be discarded.");

        ImGui::TextUnformatted("Project manifest");
        ImGui::SetNextItemWidth(native_dialogs ? -browse_width - ImGui::GetStyle().ItemSpacing.x : -1.0f);
        ImGui::InputTextWithHint("##Manifest", "Absolute path to an .omega file", &m_open_path);

        if (native_dialogs)
        {
            ImGui::SameLine();
            if (ImGui::Button("Browse...", ImVec2(browse_width, 0.0f)))
                submit(ProjectLauncherAction::BrowseProject, m_open_path);
        }

        error_text(m_error);
    }

    ImGui::EndChild();

    align_dialog_buttons(button_width);

    ImGui::BeginDisabled(m_open_path.empty());
    if (widgets::primary_button("Open", ImVec2(button_width, 0.0f)))
        submit(ProjectLauncherAction::OpenProject, m_open_path);
    ImGui::EndDisabled();

    ImGui::SameLine();
    if (ImGui::Button("Cancel", ImVec2(button_width, 0.0f)) ||
        (switching && ImGui::IsKeyPressed(ImGuiKey_Escape, false)))
    {
        m_error.clear();
        ImGui::CloseCurrentPopup();
    }

    ImGui::EndPopup();
}

void ProjectLauncher::select_template(std::string_view key)
{
    const auto& desc = m_templates.find(key)->desc;
    m_selected_template = desc.key;
    m_runtime = desc.default_runtime;
    m_template_locks.clear();
    for (const auto& module : desc.required_modules)
    {
        if (std::ranges::find(m_runtime.modules, module) == m_runtime.modules.end())
            m_runtime.modules.push_back(module);
        m_template_locks.emplace(module, "Required by this template");
    }
}

void ProjectLauncher::submit(ProjectLauncherAction action, const std::string& path, const std::string& name)
{
    try
    {
        auto filesystem_path = omega::path_from_utf8(path);

        if (action == ProjectLauncherAction::OpenProject || action == ProjectLauncherAction::CreateProject)
            filesystem_path = omega::require_absolute_path(filesystem_path);

        m_error.clear();
        m_request = ProjectLauncherRequest{action, std::move(filesystem_path), name};

        if (action == ProjectLauncherAction::CreateProject)
        {
            m_request->template_key = m_selected_template;
            m_request->runtime = m_runtime;
        }
    }
    catch (const std::exception& error)
    {
        set_error(error.what());
    }
}

std::optional<ProjectLauncherRequest> ProjectLauncher::take_request()
{
    return std::exchange(m_request, std::nullopt);
}

bool ProjectLauncher::take_settings_changed()
{
    return std::exchange(m_settings_changed, false);
}

bool ProjectLauncher::take_recent_projects_changed()
{
    return std::exchange(m_recent_projects_changed, false);
}

void ProjectLauncher::set_browsed_path(ProjectLauncherAction action, const std::filesystem::path& path)
{
    if (action == ProjectLauncherAction::BrowseProject)
        m_open_path = omega::path_to_utf8(path);
    else if (action == ProjectLauncherAction::BrowseDirectory)
        m_create_location = omega::path_to_utf8(path);

    m_error.clear();
}

void ProjectLauncher::set_error(std::string error)
{
    m_error = std::move(error);
}

} // namespace omega_editor
