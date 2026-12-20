#include <omega_project/project_serializer.hpp>
#include <omega_project/project_system.hpp>

#include <omega/core/filesystem/temporary_directory.hpp>

#include <array>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <optional>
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

std::string read_file(const std::filesystem::path& path)
{
    std::ifstream input(path, std::ios::binary);
    require(input.is_open(), "Could not read test manifest");
    return {std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
}

void write_file(const std::filesystem::path& path, std::string_view contents)
{
    std::ofstream output(path, std::ios::binary | std::ios::trunc);
    output.exceptions(std::ios::badbit | std::ios::failbit);
    output.write(contents.data(), static_cast<std::streamsize>(contents.size()));
    output.close();
}

void test_create_save_and_reopen()
{
    omega::TemporaryDirectory directory;

    omega::ProjectSystem projects;
    require(!projects.has_active_project() && projects.active_project() == nullptr, "A new system must be closed");

    // UTF-8 name; the native directory path is UTF-16 on Windows
    const std::string name = "Rendering \xC3\x81rea";
    const auto& project = projects.create({.name = name, .location = directory.path()});

    const auto id = project.desc().id;
    const auto manifest = project.manifest_path();
    const auto root = project.root_directory();
    require(project.desc().name == name, "Project name changed");
    require(id.size() == 36 && id[14] == '4' && std::string_view("89ab").find(id[19]) != std::string_view::npos,
            "Expected UUID v4");
    require(manifest.is_absolute() && std::filesystem::is_regular_file(manifest), "Manifest was not created");
    require(projects.active_project() == &project, "Created project is not active");
    require(!project.desc().startup_scene, "New project should not reference a nonexistent scene");

    const std::array directories{
        project.assets_directory(), project.assets_directory() / "Processed",
        project.scenes_directory(), project.settings_directory(),
        project.cache_directory(),  project.editor_directory(),
    };

    for (const auto& path : directories)
        require(std::filesystem::is_directory(path), "Missing project subdirectory");

    for (const auto* name : {"Meshes", "Textures", "Materials", "Models"})
        require(!std::filesystem::exists(project.assets_directory() / name), "Obsolete asset directory was created");

    const auto other_manifest = directory.path() / "other.omega";
    require_failure([&] { projects.open(other_manifest); }, "Cannot open while another project is active");
    require_failure([&] { projects.create({.name = "Other", .location = directory.path()}); },
                    "Cannot create while another project is active");
    require(projects.active_project()->desc().id == id, "Failed operation changed active project");

    const std::filesystem::path scene = "Scenes/Levels/Main.scene";
    projects.set_startup_scene(scene);
    projects.save();

    const auto stored = omega::ProjectSerializer::load(manifest);
    require(stored.startup_scene == scene && stored.name == name && stored.id == id, "Manifest did not round-trip");

    // Closing discards unsaved metadata changes; saving is explicit
    projects.set_startup_scene(std::nullopt);
    projects.close();
    require(!projects.has_active_project(), "Project did not close");

    const auto& reopened = projects.open(manifest);
    require(reopened.desc().startup_scene == scene, "Close should not write unsaved metadata");
    require(reopened.desc().id == id, "Persistent ID changed");

    projects.close();

    // Move the entire project; no serialized absolute paths should need changing
    const auto relocated = directory.path() / "Relocated";
    std::filesystem::rename(root, relocated);

    const auto& moved = projects.open(relocated / manifest.filename());
    const auto relocated_root = std::filesystem::canonical(relocated);
    require(moved.root_directory() == relocated_root, "Project root did not follow manifest location");
    require(moved.assets_directory() == relocated_root / "Assets", "Asset directory did not follow project root");
    require(moved.desc().id == id && moved.desc().startup_scene == scene, "Moved project lost metadata");

    // Save once more to test a replacement after relocation
    projects.set_startup_scene(std::nullopt);
    projects.save();
    projects.close();
    require(!projects.open(relocated / manifest.filename()).desc().startup_scene,
            "Cleared startup scene did not persist");

    projects.close();
    const auto& other = projects.create({.name = "Other", .location = directory.path()});
    require(other.desc().id != id, "Distinct projects share an identifier");
}

void test_initial_scene_template()
{
    omega::TemporaryDirectory directory;
    omega::ProjectSystem projects;

    const auto& project =
        projects.create({.name = "Sponza", .location = directory.path(), .initial_scene_template = "sponza"});
    const auto manifest = project.manifest_path();

    require(project.desc().initial_scene_template == "sponza", "Template was not stored in the new project");
    require(!project.desc().startup_scene, "Template created a nonexistent serialized scene");

    projects.close();
    require(projects.open(manifest).desc().initial_scene_template == "sponza", "Template was not restored on reopen");
    projects.close();

    const auto legacy_manifest = directory.path() / "Legacy.omega";
    write_file(
        legacy_manifest,
        R"({"format_version":1,"id":"00000000-0000-4000-8000-000000000001","name":"Legacy","startup_scene":null})");

    require(!projects.open(legacy_manifest).desc().initial_scene_template, "Legacy project should have no template");
    projects.close();

    require_failure(
        [&] { projects.create({.name = "Invalid", .location = directory.path(), .initial_scene_template = ""}); },
        "Empty template identifier was accepted");
    require(!projects.has_active_project(), "Invalid template activated a project");
    require(!std::filesystem::exists(directory.path() / "Invalid"), "Failed creation left a project directory");
}

void test_invalid_creation()
{
    omega::TemporaryDirectory directory;
    omega::ProjectSystem projects;

    const std::array invalid_names{"", ".", "..", "Bad/Name", "Bad\\Name", "NUL", "COM1.txt", "test.", "test "};
    for (const auto* name : invalid_names)
    {
        require_failure([&] { projects.create({.name = name, .location = directory.path()}); },
                        "Invalid project name was accepted");
        require(!projects.has_active_project(), "Failed creation activated a project");
    }

    require_failure([&] { projects.create({.name = "Test", .location = directory.path() / "missing"}); },
                    "Missing parent location was accepted");

    const auto existing = directory.path() / "Existing";
    std::filesystem::create_directory(existing);
    write_file(existing / "keep.txt", "keep");

    require_failure([&] { projects.create({.name = "Existing", .location = directory.path()}); },
                    "Creation overwrote an existing directory");
    require(read_file(existing / "keep.txt") == "keep", "Creation damaged existing files");
    require(!std::filesystem::exists(existing / "Existing.omega"), "Manifest was written into an existing directory");
    require(!projects.has_active_project(), "Invalid creation activated a project");
}

void test_scene_paths_and_failed_save()
{
    omega::TemporaryDirectory directory;
    omega::ProjectSystem projects;

    const auto& project = projects.create({.name = "Sandbox", .location = directory.path()});
    const auto manifest = project.manifest_path();

    const auto initial = read_file(manifest);
    const std::array<std::filesystem::path, 8> invalid_paths{
        "",
        "Scenes",
        "Assets/Main.scene",
        "Scenes/../Main.scene",
        "Scenes/./Main.scene",
        "Scenes/Levels/",
        project.root_directory() / "Scenes/Main.scene",
        "C:/Scenes/Main.scene",
    };

    for (const auto& path : invalid_paths)
    {
        require_failure([&] { projects.set_startup_scene(path); }, "Invalid startup scene accepted");
        require(!project.desc().startup_scene, "Failed setter changed startup scene");
    }

    auto invalid = project.desc();
    invalid.id = "invalid";
    require_failure([&] { omega::ProjectSerializer::save(manifest, invalid); }, "Invalid ID was serialized");
    require(read_file(manifest) == initial, "Failed save overwrote manifest");

    projects.close();
    // Opening should not modify a project just to reconstruct missing empty directories
    std::filesystem::remove(projects.open(manifest).cache_directory());
    projects.close();
    projects.open(manifest);
    require(!std::filesystem::exists(projects.active_project()->cache_directory()), "Open unexpectedly modified disk");
}

void test_runtime_configuration()
{
    omega::TemporaryDirectory directory;
    omega::ProjectSystem projects;
    const omega::ProjectRuntimeConfig pbr{{"omega.pbr"}, "pbr"};
    const auto path =
        projects.create({.name = "Runtime", .location = directory.path(), .runtime = pbr}).manifest_path();
    projects.close();
    require(projects.open(path).desc().runtime == pbr, "Runtime settings did not roundtrip");

    const auto old_manifest = read_file(path);
    require_failure([&] { projects.save_runtime_configuration({{"omega.pbr", "omega.pbr"}, "pbr"}); },
                    "Duplicate module ID was accepted");
    require_failure([&] { projects.save_runtime_configuration({{}, "pbr"}); },
                    "Pipeline was accepted for an empty module list");
    require(projects.active_project()->desc().runtime == pbr && read_file(path) == old_manifest,
            "Failed settings save changed the project");

    const omega::ProjectRuntimeConfig empty;
    projects.save_runtime_configuration(empty);
    projects.close();
    require(projects.open(path).desc().runtime == empty, "Explicit empty runtime settings were lost");
}

void test_invalid_manifests()
{
    omega::TemporaryDirectory directory;
    omega::ProjectSystem projects;
    const auto manifest = directory.path() / "Invalid.omega";

    const std::array invalid_documents{
        "{",
        "{}",
        R"({"format_version":2,"id":"00000000-0000-4000-8000-000000000001","name":"Bad","startup_scene":null})",
        R"({"format_version":1.0,"id":"00000000-0000-4000-8000-000000000001","name":"Bad","startup_scene":null})",
        R"({"format_version":1,"id":"broken","name":"Bad","startup_scene":null})",
        R"({"format_version":1,"id":"00000000-0000-4000-8000-000000000001",)"
        R"("name":"Bad","startup_scene":"../Main.scene"})",
        R"({"format_version":1,"id":"00000000-0000-4000-8000-000000000001","name":7,"startup_scene":null})",
    };

    for (const auto* document : invalid_documents)
    {
        write_file(manifest, document);

        require_failure([&] { projects.open(manifest); }, "Invalid manifest was accepted");
        require(!projects.has_active_project(), "Invalid manifest activated a project");
    }

    require_failure([&] { projects.open(directory.path() / "Missing.omega"); }, "Missing manifest was accepted");
    require_failure([&] { projects.open(directory.path() / "Other.json"); }, "Unexpected manifest extension accepted");
    require_failure([&] { projects.save(); }, "Save without a project did not fail");
}

void test_pipeline_configurations()
{
    omega::TemporaryDirectory directory;
    omega::ProjectSystem projects;
    const auto& project = projects.create({.name = "Render Profile", .location = directory.path()});
    const auto path = project.manifest_path();
    require(project.desc().pipeline_configurations.empty(), "Fresh projects should use pipeline defaults");

    projects.save_pipeline_configuration("pbr", {{"volumetric_fog", {{"enabled", true}}}});
    projects.save_pipeline_configuration("custom", {{"value", 7}});
    require_failure([&] { projects.save_pipeline_configuration("pbr", nlohmann::json::array()); },
                    "Invalid configuration should be rejected");
    projects.close();

    const auto& reopened = projects.open(path);
    require(reopened.desc().pipeline_configurations.at("pbr").at("volumetric_fog").at("enabled") == true,
            "Pipeline configuration changed on reopen");
    require(reopened.desc().pipeline_configurations.at("custom").at("value") == 7,
            "Saving one pipeline discarded another pipeline");
}

} // namespace

int main()
{
    try
    {
        test_create_save_and_reopen();
        test_initial_scene_template();
        test_invalid_creation();
        test_scene_paths_and_failed_save();
        test_invalid_manifests();
        test_runtime_configuration();
        test_pipeline_configurations();

        std::cout << "All project system tests passed\n";
        return 0;
    }
    catch (const std::exception& error)
    {
        std::cerr << "Project system test failed: " << error.what() << '\n';
        return 1;
    }
}
