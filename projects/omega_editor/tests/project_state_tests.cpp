#include <omega_project/project_system.hpp>
#include <omega_ecs/entity/entity_system.hpp>
#include <omega_ecs/component/component_system.hpp>
#include <omega_lights/lighting/directional_light.hpp>
#include <omega_shadows/shadows/directional_shadow.hpp>
#include <omega_scene/transform/transform.hpp>

#include <omega/core/filesystem/temporary_directory.hpp>
#include <oplatform/user_directories.hpp>

#include <omega_editor/project/recent_projects.hpp>
#include <omega_editor/settings/editor_settings_serializer.hpp>
#include <omega_editor/settings/editor_storage_paths.hpp>
#include <omega_editor/startup/project_startup.hpp>
#include <omega_pbr_editor/scene_template/register_scene_templates.hpp>
#include <omega_pbr_editor/scene_template/default_scene_environment.hpp>
#include <omega_pbr_editor/scene_template/templates/basic_scene_template.hpp>
#include <omega_pbr_editor/scene_template/templates/sponza_scene_template.hpp>

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <string_view>

namespace
{

void require(bool condition, std::string_view message)
{
    if (!condition)
        throw std::runtime_error(std::string(message));
}

template <typename TCallback> void require_failure(TCallback&& callback, std::string_view message)
{
    try
    {
        callback();
    }
    catch (const std::exception&)
    {
        return;
    }

    throw std::runtime_error(std::string(message));
}

nlohmann::json read_json(const std::filesystem::path& path)
{
    std::ifstream input(path, std::ios::binary);
    require(input.is_open(), "Could not read test file");
    return nlohmann::json::parse(input);
}

void write_json(const std::filesystem::path& path, const nlohmann::json& document)
{
    std::ofstream output(path, std::ios::binary | std::ios::trunc);
    output.exceptions(std::ios::badbit | std::ios::failbit);
    output << document.dump(4);
    output.close();
}

void test_editor_settings()
{
    using namespace omega_editor;

    omega::TemporaryDirectory directory;

    const auto default_paths = default_editor_storage_paths();
    require(default_paths.directory == oplatform::user_config_directory() / "Omega", "Wrong editor config root");
    require(oplatform::user_home_directory().is_absolute(), "Home directory must be absolute");
    require(oplatform::local_app_data_directory().is_absolute(), "Application data directory must be absolute");
    require(default_paths.settings_file().filename() == "EditorSettings.json", "Unexpected settings filename");
    require(default_paths.recent_projects_file().filename() == "RecentProjects.json", "Unexpected history filename");

    const EditorStoragePaths paths{directory.path() / "Config"};
    const auto file = paths.settings_file();

    auto settings = EditorSettingsSerializer::load(file);
    require(settings.startup_mode == StartupMode::ProjectLauncher, "First startup should show the launcher");
    require(!settings.default_project_directory, "No project directory should be assumed");
    require(!std::filesystem::exists(paths.directory), "Loading missing settings should not write files");

    settings.startup_mode = StartupMode::OpenLastProject;
    settings.default_project_directory = directory.path() / std::filesystem::path(u8"Proyectos \u00c1rea");

    settings.workspace.asset_budget.upload_bytes_per_update = 128ull * 1024 * 1024;
    settings.workspace.asset_budget.gpu_idle = std::chrono::seconds(45);
    settings.workspace.generate_thumbnails = false;
    settings.workspace.camera.movement_speed = 15.0f;
    settings.workspace.highlights.depth_mode = HighlightDepthMode::Always;
    settings.workspace.gizmo_snapping = true;
    settings.workspace.rotation_snap = 45.0f;
    EditorSettingsSerializer::save(file, settings);
    const auto loaded = EditorSettingsSerializer::load(file);

    require(loaded.startup_mode == settings.startup_mode, "Startup mode did not persist");
    require(loaded.default_project_directory == settings.default_project_directory, "Project location did not persist");

    require(loaded.workspace.asset_budget.upload_bytes_per_update == 128ull * 1024 * 1024 &&
                loaded.workspace.asset_budget.gpu_idle == std::chrono::seconds(45) &&
                !loaded.workspace.generate_thumbnails && loaded.workspace.camera.movement_speed == 15.0f &&
                loaded.workspace.highlights.depth_mode == HighlightDepthMode::Always &&
                loaded.workspace.gizmo_snapping && loaded.workspace.rotation_snap == 45.0f,
            "Workspace preferences did not round-trip");

    auto legacy = read_json(file);
    legacy.erase("workspace");
    write_json(file, legacy);
    require(EditorSettingsSerializer::load(file).workspace.generate_thumbnails,
            "Older settings should use workspace defaults");

    settings.default_project_directory = std::filesystem::path("relative/Projects");
    const auto original = read_json(file);

    require_failure([&] { EditorSettingsSerializer::save(file, settings); }, "Relative default directory was accepted");
    require(read_json(file) == original, "Failed save overwrote the previous settings");

    settings.default_project_directory.reset();
    settings.startup_mode = StartupMode::ProjectLauncher;
    EditorSettingsSerializer::save(file, settings);
    const auto replaced = EditorSettingsSerializer::load(file);
    require(replaced.startup_mode == StartupMode::ProjectLauncher && !replaced.default_project_directory,
            "Replacing the settings file did not persist changes");

    auto invalid = read_json(file);
    invalid["format_version"] = 2;
    write_json(file, invalid);

    require_failure([&] { EditorSettingsSerializer::load(file); }, "Unsupported settings version accepted");
    require(read_json(file) == invalid, "Loading a bad settings file changed it");

    invalid["format_version"] = 1;
    invalid["startup_mode"] = "invalid";
    write_json(file, invalid);

    require_failure([&] { EditorSettingsSerializer::load(file); }, "Invalid startup mode accepted");
}

void test_recent_projects_and_startup()
{
    using namespace omega_editor;

    omega::TemporaryDirectory directory;
    const EditorStoragePaths paths{directory.path() / "Config"};

    omega::ProjectSystem projects;
    RecentProjects recent;

    recent.load(paths.recent_projects_file());
    require(recent.entries().empty() && recent.last_opened() == nullptr, "First run has unexpected history");

    EditorSettings settings{};
    settings.startup_mode = StartupMode::OpenLastProject;
    require(!startup_project(settings, recent), "No project should open when the history is empty");

    const auto& first = projects.create({.name = "First", .location = directory.path()});
    const auto first_path = first.manifest_path();
    const auto first_id = first.desc().id;
    recent.record_opened(first);
    recent.set_pinned(first_path, true);

    projects.close();

    const auto& second = projects.create({.name = "Second", .location = directory.path()});
    const auto second_path = second.manifest_path();
    recent.record_opened(second);

    require(recent.entries().size() == 2, "Recent project was not recorded");
    require(recent.last_opened()->manifest_path == second_path, "Pinning an older project changed startup priority");
    require(startup_project(settings, recent) == second_path, "Startup selection did not choose the latest project");
    require(!startup_project(settings, recent, EditorSessionRequest{}),
            "An explicit return to the launcher must override auto reopen");
    require(startup_project(settings, recent, EditorSessionRequest{first_path}) == first_path,
            "Explicit project switch was overridden by the last-opened project");

    settings.startup_mode = StartupMode::ProjectLauncher;
    require(!startup_project(settings, recent), "Launcher mode selected an automatic project");
    require(startup_project(settings, recent, EditorSessionRequest{first_path}) == first_path,
            "Explicit project switch was overridden by launcher mode");

    recent.save(paths.recent_projects_file());

    RecentProjects restored;
    restored.load(paths.recent_projects_file());
    require(restored.entries().size() == 2, "Recent projects did not survive reload");
    require(restored.last_opened()->manifest_path == second_path, "Recent project order changed after reload");
    require(restored.entries().back().pinned, "Pinned status did not survive reload");
    require(restored.entries().back().id == first_id, "Project identifier did not survive reload");
    require(restored.entries().back().last_opened == recent.entries().back().last_opened, "Timestamp did not persist");

    projects.close();
    restored.record_opened(projects.open(first_path));
    require(restored.entries().size() == 2, "Reopening created a duplicate recent project");
    require(restored.last_opened()->manifest_path == first_path && restored.last_opened()->pinned,
            "Reopening did not preserve the pin or update recency");

    projects.close();
    restored.record_opened(projects.open(second_path));
    projects.close();

    std::filesystem::remove(second_path);
    settings.startup_mode = StartupMode::OpenLastProject;

    require(!startup_project(settings, restored), "Missing latest project should fall back to the launcher");
    require(startup_project(settings, restored, EditorSessionRequest{second_path}) == second_path,
            "An unavailable explicit target must be reported rather than silently reopening another project");
    require(restored.entries().size() == 2, "Missing project was removed automatically");

    require(restored.remove(first_path), "Could not remove recent project");
    require(std::filesystem::is_regular_file(first_path), "Removing recent history deleted a real project");
    require(!restored.remove(first_path), "Removing a nonexistent entry reported success");
    require(!restored.set_pinned(first_path, true), "Pinning a nonexistent entry reported success");
}

void test_project_switch_validation()
{
    using namespace omega_editor;

    omega::TemporaryDirectory directory;
    omega::ProjectSystem current;
    omega::ProjectSystem candidate;
    SceneTemplateRegistry templates;
    register_scene_templates(templates);

    const auto& active = current.create({.name = "Current", .location = directory.path()});
    const auto active_path = active.manifest_path();

    const auto unknown_path =
        candidate
            .create({.name = "Unknown", .location = directory.path(), .initial_scene_template = "unknown-template"})
            .manifest_path();
    candidate.close();

    require_failure([&] { open_editor_project(candidate, unknown_path, templates); }, "Unknown template was accepted");
    require(!candidate.has_active_project(), "Invalid switch left a candidate project open");
    require(current.active_project() && current.active_project()->manifest_path() == active_path,
            "Invalid switch changed the current project");

    const auto target_path =
        candidate.create({.name = "Target", .location = directory.path(), .initial_scene_template = "sponza"})
            .manifest_path();
    candidate.close();

    const auto& target = open_editor_project(candidate, target_path, templates);
    require(target.manifest_path() == target_path && initial_scene_template(target.desc(), templates),
            "Valid switch target could not be opened");
    require(current.active_project() && current.active_project()->manifest_path() == active_path,
            "Candidate validation changed the current project");
    const auto settings = templates.find("sponza")->desc.initial_budget.value();
    auto budget = EditorSettingsSerializer::read_budget(settings);
    budget.gpu_bytes = 6789ull << 20;
    candidate.save_asset_budget(EditorSettingsSerializer::write_budget(budget));
    candidate.close();
    const auto& reopened = candidate.open(target_path);
    require(EditorSettingsSerializer::read_budget(reopened.desc().asset_budget.value()).gpu_bytes == budget.gpu_bytes,
            "The saved project budget did not survive a reopen");
    require(!current.active_project()->desc().asset_budget, "Project budget leaked into a different project");
}

void test_scene_template_registry()
{
    using namespace omega_editor;

    SceneTemplateRegistry templates;
    require_failure([&] { (void)templates.default_template(); }, "An empty registry has a default");
    register_scene_templates(templates);

    require(templates.entries().size() == 6, "Built-in templates were not registered");
    for (const auto* key : {"sponza", "intel_sponza", "bistro_exterior", "bistro_interior", "san_miguel"})
    {
        const auto* entry = templates.find(key);
        require(entry && entry->desc.default_runtime.default_pipeline == "pbr", "Missing PBR template");
        require(entry->desc.initial_configurations.contains("pbr") && !entry->desc.opening_camera.empty(),
                "Missing showcase configuration or opening view");
        require(entry->desc.initial_budget &&
                    entry->desc.initial_budget->at("gpu_bytes").get<uint64_t>() > (512ull << 20),
                "Missing project budget");
        require(entry->desc.validate_assets && !entry->desc.icon_lines.empty() && entry->create(),
                "Incomplete template registration");
    }
    const auto* basic = templates.find("basic");
    const auto* sponza = templates.find("sponza");
    require(basic && sponza && basic == &templates.default_template(), "Unexpected registered templates");

    const auto first = basic->create();
    const auto second = basic->create();
    require(first && second && first.get() != second.get(), "Template factory reused an instance");
    require(dynamic_cast<BasicSceneTemplate*>(first.get()) != nullptr, "Incorrect Basic factory");
    const auto imported = sponza->create();
    require(dynamic_cast<SponzaSceneTemplate*>(imported.get()) != nullptr, "Incorrect Sponza factory");
    require_failure([&] { templates.register_template<BasicSceneTemplate>({.key = "basic", .name = "Duplicate"}); },
                    "Duplicate scene template key was accepted");
    require_failure([&] { templates.register_template<BasicSceneTemplate>({.key = "", .name = "Empty"}); },
                    "Empty scene template key was accepted");
    require(!templates.find("unknown"), "Unknown template was found");

    omega::ProjectDesc desc{};
    require(initial_scene_template(desc, templates) == basic, "Legacy project did not select the default template");
    desc.initial_scene_template = "sponza";
    require(initial_scene_template(desc, templates) == sponza, "Persisted template was not selected");
    desc.initial_scene_template = "removed-template";
    require_failure([&] { (void)initial_scene_template(desc, templates); }, "Unknown new project template accepted");
    desc.startup_scene = "Scenes/Main.scene";
    require(!initial_scene_template(desc, templates), "Saved scene depended on a removed template");
}

void test_default_scene_environment()
{
    omega::EventSystem events;
    omega::EntitySystem entities(events);
    omega::ComponentSystem components(events, entities);

    omega_editor::create_default_scene_environment(entities, components);
    events.swap_all_buffers();
    entities.update();
    components.update();

    const auto lights = components.entities_with<omega::DirectionalLight>();
    require(lights.size() == 1, "Default scene should have one directional light");
    const auto light = lights.front();
    require(components.has<omega::Transform>(light) && components.has<omega::DirectionalShadow>(light),
            "Default environment is missing components");
    require(components.get<omega::DirectionalLight>(light)->intensity == 2.0f, "Default sun intensity changed");
}

void test_history_capacity()
{
    using namespace omega_editor;

    omega::TemporaryDirectory directory;
    omega::ProjectSystem projects;
    RecentProjects recent;

    const auto& pinned = projects.create({.name = "Pinned", .location = directory.path()});
    const auto pinned_path = pinned.manifest_path();
    recent.record_opened(pinned);
    recent.set_pinned(pinned_path, true);
    projects.close();

    for (size_t i = 0; i < RecentProjects::max_unpinned_projects + 4; ++i)
    {
        const auto& project = projects.create({.name = "Project_" + std::to_string(i), .location = directory.path()});

        recent.record_opened(project);
        projects.close();
    }

    require(recent.entries().size() == RecentProjects::max_unpinned_projects + 1, "History capacity is incorrect");
    require(recent.entries().back().manifest_path == pinned_path && recent.entries().back().pinned,
            "Pinned entry was evicted");
    require(recent.set_pinned(pinned_path, false), "Could not unpin project");

    require(recent.entries().size() == RecentProjects::max_unpinned_projects, "Unpinning did not maintain the limit");
    require(std::filesystem::exists(pinned_path), "History pruning deleted a real project");
}

void test_failed_history_load()
{
    using namespace omega_editor;

    omega::TemporaryDirectory directory;
    const EditorStoragePaths paths{directory.path() / "Config"};

    omega::ProjectSystem projects;
    RecentProjects recent;
    recent.record_opened(projects.create({.name = "Persistent", .location = directory.path()}));
    recent.save(paths.recent_projects_file());

    const auto correct = read_json(paths.recent_projects_file());

    auto invalid = correct;
    invalid["projects"].push_back(invalid["projects"][0]);
    write_json(paths.recent_projects_file(), invalid);

    require_failure([&] { recent.load(paths.recent_projects_file()); }, "Duplicate manifest path accepted");
    require(recent.entries().size() == 1, "Failed load erased the existing registry");
    require(read_json(paths.recent_projects_file()) == invalid, "Failed load changed the invalid file");

    invalid = correct;
    invalid["projects"][0]["last_opened"] = 1.5;
    write_json(paths.recent_projects_file(), invalid);

    require_failure([&] { recent.load(paths.recent_projects_file()); }, "Invalid timestamp accepted");
    require(recent.entries().size() == 1, "Invalid timestamp changed the existing registry");

    invalid = correct;
    invalid["projects"][0]["manifest_path"] = "relative.omega";
    write_json(paths.recent_projects_file(), invalid);

    require_failure([&] { recent.load(paths.recent_projects_file()); }, "Relative project path accepted");
    require(recent.entries().size() == 1, "Invalid path changed the existing registry");
}

} // namespace

int main()
{
    try
    {
        test_editor_settings();
        test_recent_projects_and_startup();
        test_project_switch_validation();
        test_scene_template_registry();
        test_default_scene_environment();
        test_history_capacity();
        test_failed_history_load();

        std::cout << "All editor project state tests passed\n";
        return 0;
    }
    catch (const std::exception& error)
    {
        std::cerr << "Editor project state test failed: " << error.what() << '\n';
        return 1;
    }
}
