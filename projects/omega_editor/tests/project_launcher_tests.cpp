#include <omega/core/filesystem/path.hpp>
#include <omega/core/filesystem/temporary_directory.hpp>
#include <omega/project/project_system.hpp>

#include <omega_editor/startup/project_launcher.hpp>
#include <omega_editor/startup/project_startup.hpp>
#include <omega_editor/ui/fonts.hpp>
#include <omega_editor/ui/style.hpp>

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
                          omega_editor::RecentProjects& projects)
{
    using namespace omega_editor;

    const auto* sponza = find_scene_template(SceneTemplateId::Sponza);
    require(sponza && sponza->model_asset == "models/sponza_glTF/Sponza.gltf", "Sponza template is missing its asset");
    require(find_scene_template("sponza") == sponza, "Persistent template key does not resolve");

    const auto* basic = find_scene_template(SceneTemplateId::Basic);
    require(basic && basic->model_asset.empty(), "Basic scene should not import a model");

    omega::ProjectDesc desc{};
    desc.initial_scene_template = "sponza";
    require(initial_scene_template(desc) == sponza, "Project template is not restored");
    desc.startup_scene = "Scenes/Main.scene";
    require(!initial_scene_template(desc), "Template overrides a serialized scene");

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

    for (size_t index = 0; index < scene_templates.size(); ++index)
    {
        const float card_width = (panel->Size.x - 10.0f) * 0.5f;
        const float x = panel->Pos.x + card_width * 0.5f + (card_width + 10.0f) * static_cast<float>(index);
        const float y = panel->Pos.y + 32.0f;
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
                    request->template_id == scene_templates[index].id && !request->name.empty() &&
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
    require(request && request->action == ProjectLauncherAction::CreateProject &&
                request->template_id == SceneTemplateId::Sponza,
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

    const ImVec2 expected_size(540.0f, 370.0f);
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

void test_launcher_rendering()
{
    const TestImGuiContext context;
    const omega::TemporaryDirectory directory;

    ImGuiIO& io = ImGui::GetIO();
    io.DisplaySize = ImVec2(960.0f, 620.0f);
    io.DeltaTime = 1.0f / 60.0f;
    io.IniFilename = nullptr;

    omega_editor::style::apply(ImGui::GetStyle());
    omega_editor::fonts::initialize(directory.path());

    // Headless renderer: build the font atlas and supply a dummy texture identifier
    unsigned char* pixels = nullptr;
    int width = 0;
    int height = 0;

    io.Fonts->GetTexDataAsRGBA32(&pixels, &width, &height);
    io.Fonts->SetTexID(1);

    omega_editor::EditorSettings settings;
    omega_editor::RecentProjects projects;

    omega_editor::ProjectLauncher launcher(directory.path(), projects);
    render(launcher, settings, projects);
    test_scene_templates(launcher, settings, projects);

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

} // namespace

int main()
{
    try
    {
        test_launcher_rendering();
        std::cout << "Project launcher rendering test passed\n";
        return 0;
    }
    catch (const std::exception& error)
    {
        std::cerr << "Project launcher test failed: " << error.what() << '\n';
        return 1;
    }
}
