#include <omega_editor/layout/action_icons.hpp>
#include <omega_editor/project/project_icons.hpp>
#include <omega/core/filesystem/path.hpp>
#include <omega/core/filesystem/temporary_directory.hpp>
#include <omega_project/project_system.hpp>

#include <omega_editor/startup/project_launcher.hpp>
#include <omega_editor/startup/project_startup.hpp>
#include <omega_pbr_editor/scene_template/register_scene_templates.hpp>
#include <omega_editor/ui/fonts.hpp>
#include <omega_editor/ui/style.hpp>
#include <omega_editor/widgets/icon_menu.hpp>

#include <imgui.h>
#include <imgui_internal.h>

#include <cmath>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>
#include <string_view>

namespace
{

class TestImGuiContext
{
  public:
    TestImGuiContext()
    {
        IMGUI_CHECKVERSION();
        ImGui::CreateContext();
    }

    ~TestImGuiContext() { ImGui::DestroyContext(); }

    TestImGuiContext(const TestImGuiContext&) = delete;
    TestImGuiContext& operator=(const TestImGuiContext&) = delete;
};

void require(bool condition, std::string_view message)
{
    if (!condition)
        throw std::runtime_error(std::string(message));
}

void render(omega_editor::ProjectLauncher& launcher, omega_editor::EditorSettings& settings,
            omega_editor::RecentProjects& projects, float title_bar_height = 0.0f)
{
    ImGui::NewFrame();
    launcher.render(settings, projects, true, title_bar_height);
    ImGui::Render();

    const auto* draw_data = ImGui::GetDrawData();
    require(draw_data && draw_data->Valid && draw_data->TotalVtxCount > 0, "Launcher produced no render data");
    require(!launcher.take_request(), "Launcher emitted an action without user input");
    require(!launcher.take_recent_projects_changed(), "Launcher changed history without user input");
    require(!launcher.take_settings_changed(), "Launcher changed settings without user input");
}

void click(omega_editor::ProjectLauncher& launcher, omega_editor::EditorSettings& settings,
           omega_editor::RecentProjects& projects, ImVec2 position)
{
    ImGuiIO& io = ImGui::GetIO();
    io.AddMousePosEvent(position.x, position.y);
    render(launcher, settings, projects, 32.0f);

    io.AddMouseButtonEvent(0, true);
    render(launcher, settings, projects, 32.0f);

    io.AddMouseButtonEvent(0, false);
    ImGui::NewFrame();
    launcher.render(settings, projects, true, 32.0f);
    ImGui::Render();
}

void test_scene_templates(omega_editor::ProjectLauncher& launcher, omega_editor::EditorSettings& settings,
                          omega_editor::RecentProjects& projects, const omega_editor::SceneTemplateRegistry& templates)
{
    using namespace omega_editor;

    const auto* sponza = templates.find("sponza");
    require(sponza && sponza->desc.icon == SceneTemplateIcon::Model, "Sponza template is missing");
    const auto* basic = templates.find("basic");
    require(basic && basic == &templates.default_template(), "Basic scene is not the default");

    omega::ProjectDesc desc{};
    desc.initial_scene_template = "sponza";
    require(initial_scene_template(desc, templates) == sponza, "Project template is not restored");
    desc.startup_scene = "Scenes/Main.scene";
    require(!initial_scene_template(desc, templates), "Template overrides a serialized scene");

    render(launcher, settings, projects, 32.0f);

    const ImGuiWindow* root = ImGui::FindWindowByName("##ProjectLauncher");
    require(root && root->DC.ChildWindows.Size >= 2, "Project template panel is missing");

    // The preference control is a toggle, not an action that opens a project
    const ImVec2 preference_position(root->Pos.x + root->Size.x - 24.0f - 19.0f, root->Pos.y + 20.0f + 19.0f);
    click(launcher, settings, projects, preference_position);
    require(launcher.take_settings_changed() && settings.startup_mode == StartupMode::OpenLastProject,
            "Startup preference icon did not enable auto reopen");

    click(launcher, settings, projects, preference_position);
    require(launcher.take_settings_changed() && settings.startup_mode == StartupMode::ProjectLauncher,
            "Startup preference icon did not disable auto reopen");

    const ImGuiWindow* panel = root->DC.ChildWindows.front();

    for (size_t index = 0; index < templates.entries().size(); ++index)
    {
        // The 960 px fixture fits four launcher shortcuts per row
        const float card_width = (panel->Size.x - 30.0f) * 0.25f;
        const float x = panel->Pos.x + card_width * 0.5f + (card_width + 10.0f) * static_cast<float>(index % 4);
        const float y = panel->Pos.y + 32.0f + 74.0f * static_cast<float>(index / 4);
        click(launcher, settings, projects, ImVec2(x, y));

        require(!launcher.take_request(), "Template shortcut opened a scene without creating a project");

        // Let ImGui finish its popup appearing frame before clicking the footer
        render(launcher, settings, projects, 32.0f);
        const ImGuiWindow* modal = ImGui::FindWindowByName("New Project");
        require(modal && modal->Active, "Template shortcut did not open the New Project dialog");

        const float create_x = modal->Pos.x + modal->Size.x - 24.0f - 100.0f - 10.0f - 50.0f;
        const float create_y = modal->Pos.y + modal->Size.y - 20.0f - ImGui::GetFrameHeight() * 0.5f;
        click(launcher, settings, projects, ImVec2(create_x, create_y));

        const auto request = launcher.take_request();
        require(request && request->action == ProjectLauncherAction::CreateProject &&
                    request->template_key == templates.entries()[index].desc.key && !request->name.empty() &&
                    !request->path.empty(),
                "Create Project did not carry the selected initial template");
        require(!launcher.take_recent_projects_changed(), "Template selection changed recent projects");
        require(!launcher.take_settings_changed(), "Template selection changed settings");

        ImGui::NewFrame();
        ImGui::ClosePopupToLevel(0, true);
        launcher.render(settings, projects, true, 32.0f);
        ImGui::Render();
        render(launcher, settings, projects, 32.0f);
    }

    const ImVec2 new_project_position(root->Pos.x + root->Size.x - 24.0f - 38.0f - 10.0f - 77.0f,
                                      root->Pos.y + 20.0f + 19.0f);
    click(launcher, settings, projects, new_project_position);
    render(launcher, settings, projects, 32.0f);

    const ImGuiWindow* modal = ImGui::FindWindowByName("New Project");
    require(modal && modal->Active && !modal->DC.ChildWindows.empty(), "New Project button did not open the form");
    const auto* fields = modal->DC.ChildWindows.front();
    require(!fields->DC.ChildWindows.empty(), "New Project form has no template picker");

    const auto* picker = fields->DC.ChildWindows.front();
    const float card_width = (picker->Size.x - 10.0f) * 0.5f;
    click(launcher, settings, projects, ImVec2(picker->Pos.x + card_width * 1.5f + 10.0f, picker->Pos.y + 32.0f));

    const float create_x = modal->Pos.x + modal->Size.x - 24.0f - 100.0f - 10.0f - 50.0f;
    const float create_y = modal->Pos.y + modal->Size.y - 20.0f - ImGui::GetFrameHeight() * 0.5f;
    click(launcher, settings, projects, ImVec2(create_x, create_y));

    const auto request = launcher.take_request();
    require(request && request->action == ProjectLauncherAction::CreateProject && request->template_key == "sponza",
            "The New Project template picker did not change the selected initial scene");

    ImGui::NewFrame();
    ImGui::ClosePopupToLevel(0, true);
    launcher.render(settings, projects, true, 32.0f);
    ImGui::Render();
}

void click_last_project_action(omega_editor::ProjectLauncher& launcher, omega_editor::EditorSettings& settings,
                               omega_editor::RecentProjects& projects, int action)
{
    auto& tables = ImGui::GetCurrentContext()->Tables;
    require(tables.GetMapSize() == 1, "Expected the recent-project table");

    const ImGuiTable* table = tables.TryGetMapData(0);
    require(table && table->ColumnsCount == 3, "Recent-project table is missing the actions column");

    const float x = table->Columns[2].WorkMinX + 15.0f + 36.0f * static_cast<float>(action);
    const float y = table->RowPosY1 + ImGui::GetStyle().CellPadding.y + 23.0f;

    ImGuiIO& io = ImGui::GetIO();
    io.AddMousePosEvent(x, y);

    render(launcher, settings, projects, 32.0f);
    io.AddMouseButtonEvent(0, true);
    render(launcher, settings, projects, 32.0f);

    io.AddMouseButtonEvent(0, false);
    ImGui::NewFrame();
    launcher.render(settings, projects, true, 32.0f);
    ImGui::Render();
}

void require_modal_bounds(const char* label, ImVec2 size)
{
    const ImGuiWindow* modal = ImGui::FindWindowByName(label);
    require(modal && modal->Active, "Expected an open project modal");

    const ImVec2 center = ImGui::GetMainViewport()->GetCenter();
    require(std::abs(modal->Size.x - size.x) < 1.0f && std::abs(modal->Size.y - size.y) < 1.0f,
            "Project modal changed size");
    require(std::abs(modal->Pos.x + modal->Size.x * 0.5f - center.x) < 1.0f &&
                std::abs(modal->Pos.y + modal->Size.y * 0.5f - center.y) < 1.0f,
            "Project modal is not centered");
}

void test_project_modals(omega_editor::ProjectLauncher& launcher, omega_editor::EditorSettings& settings,
                         omega_editor::RecentProjects& projects, const std::filesystem::path& directory)
{
    // Open the popup by its actual launcher ID in the headless ImGui context
    ImGuiWindow* root = ImGui::FindWindowByName("##ProjectLauncher");
    require(root != nullptr, "Launcher root was not rendered");

    ImGui::NewFrame();
    ImGui::OpenPopupEx(root->GetID("New Project"));
    launcher.render(settings, projects, true, 32.0f);
    ImGui::Render();

    const ImVec2 expected_size(580.0f, 500.0f);
    require_modal_bounds("New Project", expected_size);

    // Long paths and validation errors must not resize or displace the modal
    launcher.set_browsed_path(omega_editor::ProjectLauncherAction::BrowseDirectory,
                              directory / std::string(200, 'a') / std::string(200, 'b'));
    launcher.set_error(std::string(1000, 'x'));
    render(launcher, settings, projects, 32.0f);
    require_modal_bounds("New Project", expected_size);

    ImGui::NewFrame();
    ImGui::ClosePopupToLevel(0, true);
    ImGui::OpenPopupEx(root->GetID("Open Project"));
    launcher.render(settings, projects, true, 32.0f);
    ImGui::Render();

    require_modal_bounds("Open Project", ImVec2(500.0f, 220.0f));
    launcher.set_browsed_path(omega_editor::ProjectLauncherAction::BrowseProject,
                              directory / std::string(200, 'a') / std::string(200, 'b') / "Test.omega");
    render(launcher, settings, projects, 32.0f);
    require_modal_bounds("Open Project", ImVec2(500.0f, 220.0f));
}

void initialize_headless_imgui(const std::filesystem::path& fonts_directory, ImVec2 display_size)
{
    ImGuiIO& io = ImGui::GetIO();
    io.DisplaySize = display_size;
    io.DeltaTime = 1.0f / 60.0f;
    io.IniFilename = nullptr;

    omega_editor::style::apply(ImGui::GetStyle());
    omega_editor::fonts::initialize(fonts_directory);

    // Headless renderer: build the font atlas and supply a dummy texture identifier
    unsigned char* pixels = nullptr;
    int width = 0;
    int height = 0;

    io.Fonts->GetTexDataAsRGBA32(&pixels, &width, &height);
    io.Fonts->SetTexID(1);
}

void test_launcher_rendering()
{
    const TestImGuiContext context;
    const omega::TemporaryDirectory directory;

    initialize_headless_imgui(directory.path(), ImVec2(960.0f, 620.0f));
    ImGuiIO& io = ImGui::GetIO();

    omega_editor::EditorSettings settings;
    omega_editor::RecentProjects projects;

    omega_editor::SceneTemplateRegistry templates;
    omega_editor::register_scene_templates(templates);
    omega_editor::ProjectLauncher launcher(directory.path(), projects, templates);
    render(launcher, settings, projects);
    test_scene_templates(launcher, settings, projects, templates);

    omega::ProjectSystem system;
    const auto& first = system.create({.name = "First Project", .location = directory.path()});
    const auto first_path = first.manifest_path();
    projects.record_opened(first);
    projects.set_pinned(first_path, true);

    system.close();
    const auto& second = system.create({.name = "Second Project", .location = directory.path()});
    const auto second_path = second.manifest_path();
    projects.record_opened(second);

    system.close();
    std::filesystem::remove(second_path);

    launcher.refresh_projects(projects);
    launcher.set_error("The previous project is unavailable.");
    render(launcher, settings, projects);

    require(projects.entries().size() == 2, "Rendering removed a missing project");
    require(projects.entries().back().pinned, "Rendering changed the project pin");

    render(launcher, settings, projects, 32.0f);
    const ImGuiWindow* root = ImGui::FindWindowByName("##ProjectLauncher");
    require(root && root->Pos.y == 32.0f && root->Size.y == 588.0f, "Launcher overlaps the title bar");

    const ImGuiTable* table = ImGui::GetCurrentContext()->Tables.TryGetMapData(0);
    require(table != nullptr, "Recent projects table was not rendered");

    for (int column = 0; column < 3; ++column)
    {
        const float x = table->Columns[column].WorkMinX + 4.0f;
        const float y = table->OuterRect.Min.y + 10.0f;
        io.AddMousePosEvent(x, y);
        render(launcher, settings, projects, 32.0f);
        require(ImGui::GetCurrentContext()->HoveredId == 0, "Recent project header is interactive");
    }

    click_last_project_action(launcher, settings, projects, 0);
    const auto request = launcher.take_request();
    require(request && request->action == omega_editor::ProjectLauncherAction::OpenProject &&
                request->path == second_path,
            "The inline open button selected the wrong project");

    click_last_project_action(launcher, settings, projects, 2);
    const char* copied = ImGui::GetClipboardText();
    require(copied && omega::path_from_utf8(copied) == second_path, "The inline copy button copied the wrong path");

    click_last_project_action(launcher, settings, projects, 1);
    require(launcher.take_recent_projects_changed() && projects.entries().front().pinned,
            "The inline pin button did not update the recent-project registry");

    render(launcher, settings, projects, 32.0f);

    click_last_project_action(launcher, settings, projects, 3);
    require(launcher.take_recent_projects_changed() && projects.entries().size() == 1,
            "The inline remove button did not remove the recent-project entry");
    require(std::filesystem::is_regular_file(first_path), "Removing a recent project deleted its manifest");

    test_project_modals(launcher, settings, projects, directory.path());
}

void test_icon_menu()
{
    using namespace omega_editor;

    const TestImGuiContext context;
    const omega::TemporaryDirectory directory;
    initialize_headless_imgui(directory.path(), ImVec2(1280.0f, 720.0f));

    ImVec2 menu_center{};
    ImVec2 submenu_center{};
    ImVec2 item_center{};
    bool recent_open = false;
    bool selected = false;

    const auto item_rect_center = []
    {
        const auto min = ImGui::GetItemRectMin();
        const auto max = ImGui::GetItemRectMax();
        return ImVec2((min.x + max.x) * 0.5f, (min.y + max.y) * 0.5f);
    };

    const auto render_menu = [&]
    {
        ImGui::NewFrame();
        if (ImGui::BeginMainMenuBar())
        {
            const bool open = widgets::begin_icon_menu("Project", icons::draw_open_folder);
            menu_center = item_rect_center();
            if (open)
            {
                widgets::icon_menu_item("New Project...", icons::draw_plus);
                widgets::icon_menu_item("Open Project...", icons::draw_open_folder);
                recent_open = widgets::begin_icon_menu("Open Recent", icons::draw_history);
                submenu_center = item_rect_center();
                if (recent_open)
                {
                    if (widgets::icon_menu_item("Target", icons::draw_pin_filled))
                        selected = true;

                    item_center = item_rect_center();
                    ImGui::EndMenu();
                }

                ImGui::Separator();
                widgets::icon_menu_item("Return to Launcher...", icons::draw_grid);
                ImGui::EndMenu();
            }

            ImGui::EndMainMenuBar();
        }
        ImGui::Render();
    };

    auto& io = ImGui::GetIO();
    render_menu();
    io.AddMousePosEvent(menu_center.x, menu_center.y);
    render_menu();
    io.AddMouseButtonEvent(0, true);
    render_menu();
    io.AddMouseButtonEvent(0, false);
    render_menu();
    render_menu();

    require(submenu_center.x > 0.0f && submenu_center.y > menu_center.y, "Icon menu did not open");

    io.AddMousePosEvent(submenu_center.x, submenu_center.y);
    render_menu();
    render_menu();
    require(recent_open, "Icon submenu did not open");
    render_menu();

    io.AddMousePosEvent(item_center.x, item_center.y);
    render_menu();
    io.AddMouseButtonEvent(0, true);
    render_menu();
    io.AddMouseButtonEvent(0, false);
    render_menu();
    require(selected, "Icon menu item did not emit a selection");
}

bool render_switch(omega_editor::ProjectLauncher& launcher, const omega_editor::ProjectMenuRequest& menu,
                   bool opening = false)
{
    ImGui::NewFrame();
    ImGui::Begin("Editor");
    ImGui::TextUnformatted("Current scene");
    ImGui::End();

    const bool active = launcher.render_editor_dialog(menu, true, opening);
    ImGui::Render();

    return active;
}

bool click_switch(omega_editor::ProjectLauncher& launcher, const omega_editor::ProjectMenuRequest& menu,
                  ImVec2 position)
{
    ImGuiIO& io = ImGui::GetIO();
    io.AddMousePosEvent(position.x, position.y);
    require(render_switch(launcher, menu), "Project dialog closed before click");

    io.AddMouseButtonEvent(0, true);
    require(render_switch(launcher, menu), "Project dialog closed while button was pressed");

    io.AddMouseButtonEvent(0, false);
    return render_switch(launcher, menu);
}

ImVec2 modal_button(const char* title, bool cancel)
{
    const auto* modal = ImGui::FindWindowByName(title);
    require(modal && modal->Active, "Expected an active project dialog");
    return {modal->Pos.x + modal->Size.x - 24.0f - 50.0f - (cancel ? 0.0f : 110.0f),
            modal->Pos.y + modal->Size.y - 20.0f - ImGui::GetFrameHeight() * 0.5f};
}

void test_switch_dialog()
{
    using namespace omega_editor;

    const TestImGuiContext context;
    const omega::TemporaryDirectory directory;
    initialize_headless_imgui(directory.path(), ImVec2(1280.0f, 720.0f));

    RecentProjects recent;
    omega::ProjectSystem system;
    const auto& project = system.create({.name = "Target", .location = directory.path()});
    const auto manifest = project.manifest_path();
    recent.record_opened(project);

    SceneTemplateRegistry templates;
    register_scene_templates(templates);
    ProjectLauncher launcher(directory.path(), recent, templates);

    const ProjectMenuRequest open_recent{ProjectMenuAction::OpenRecentProject, manifest};
    require(render_switch(launcher, open_recent, true), "Recent project did not open a confirmation");
    require(render_switch(launcher, open_recent), "Confirmation closed without input");
    require_modal_bounds("Open Recent Project?", ImVec2(460.0f, 240.0f));
    require(!launcher.take_request(), "Opening a confirmation emitted an action");
    require(click_switch(launcher, open_recent, modal_button("Open Recent Project?", false)),
            "Confirmation closed before processing its request");
    auto request = launcher.take_request();
    require(request && request->action == ProjectLauncherAction::OpenProject && request->path == manifest,
            "Recent project selection requested the wrong manifest");

    launcher.set_error("Project could not be opened.");
    require(render_switch(launcher, open_recent), "A failed open closed its dialog");
    require(!click_switch(launcher, open_recent, modal_button("Open Recent Project?", true)),
            "Cancel did not close recent project confirmation");
    require(!launcher.take_request(), "Cancel emitted a project action");

    const ProjectMenuRequest create{ProjectMenuAction::NewProject, {}};
    require(render_switch(launcher, create, true), "New Project did not open its form directly");
    require(render_switch(launcher, create), "New Project form closed without input");
    require_modal_bounds("New Project", ImVec2(580.0f, 540.0f));

    const auto* modal = ImGui::FindWindowByName("New Project");
    require(modal && !modal->DC.ChildWindows.empty(), "New Project fields are missing");
    const auto* fields = modal->DC.ChildWindows.front();
    require(!fields->DC.ChildWindows.empty(), "New Project template picker is missing");
    const auto* picker = fields->DC.ChildWindows.front();
    const float card_width = (picker->Size.x - 10.0f) * 0.5f;
    require(click_switch(launcher, create, ImVec2(picker->Pos.x + card_width * 1.5f + 10.0f, picker->Pos.y + 32.0f)),
            "Template click closed the form");

    require(click_switch(launcher, create, modal_button("New Project", false)),
            "New Project form closed before processing its request");
    request = launcher.take_request();
    require(request && request->action == ProjectLauncherAction::CreateProject && request->template_key == "sponza",
            "New Project form did not carry its initial scene template");
    require(!click_switch(launcher, create, modal_button("New Project", true)), "Cancel did not close New Project");

    const ProjectMenuRequest open{ProjectMenuAction::OpenProject, {}};
    require(render_switch(launcher, open, true), "Open Project did not open its form directly");
    require(render_switch(launcher, open), "Open Project form closed without input");
    require_modal_bounds("Open Project", ImVec2(500.0f, 260.0f));
    launcher.set_browsed_path(ProjectLauncherAction::BrowseProject, manifest);
    require(render_switch(launcher, open), "Setting the browsed path closed Open Project");
    require(click_switch(launcher, open, modal_button("Open Project", false)),
            "Open Project form closed before processing its request");
    request = launcher.take_request();
    require(request && request->action == ProjectLauncherAction::OpenProject && request->path == manifest,
            "Open Project form did not request the chosen manifest");
    require(!click_switch(launcher, open, modal_button("Open Project", true)), "Cancel did not close Open Project");

    const ProjectMenuRequest return_to_launcher{ProjectMenuAction::ReturnToLauncher, {}};
    require(render_switch(launcher, return_to_launcher, true), "Return to Launcher did not open a confirmation");
    require(render_switch(launcher, return_to_launcher), "Return confirmation closed without input");
    require(!click_switch(launcher, return_to_launcher, modal_button("Return to Launcher?", true)),
            "Cancel did not close Return to Launcher");
    require(!launcher.take_request(), "Cancel emitted a return request");

    require(render_switch(launcher, return_to_launcher, true), "Could not reopen Return to Launcher");
    require(render_switch(launcher, return_to_launcher), "Reopened confirmation closed without input");
    require(click_switch(launcher, return_to_launcher, modal_button("Return to Launcher?", false)),
            "Return confirmation closed before processing its request");

    request = launcher.take_request();
    require(request && request->action == ProjectLauncherAction::ReturnToLauncher,
            "Return confirmation did not emit a return request");
    require(!launcher.take_settings_changed() && !launcher.take_recent_projects_changed(),
            "Editor dialogs modified persistent configuration");
}

} // namespace

int main()
{
    try
    {
        test_launcher_rendering();
        test_icon_menu();
        test_switch_dialog();
        std::cout << "Project launcher rendering test passed\n";
        return 0;
    }
    catch (const std::exception& error)
    {
        std::cerr << "Project launcher test failed: " << error.what() << '\n';
        return 1;
    }
}
