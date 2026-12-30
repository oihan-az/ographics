#include <omega_editor/settings/editor_settings_serializer.hpp>

#include <omega/core/filesystem/atomic_file_writer.hpp>
#include <omega/core/filesystem/file_io.hpp>
#include <omega/core/filesystem/path.hpp>

#include <nlohmann/json.hpp>

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string_view>

namespace omega_editor
{

namespace
{

constexpr uint32_t format_version = 1;
constexpr size_t max_file_size = 1024 * 1024;

std::string_view startup_mode_name(StartupMode mode)
{
    switch (mode)
    {
    case StartupMode::ProjectLauncher:
        return "project_launcher";
    case StartupMode::OpenLastProject:
        return "open_last_project";
    }

    throw std::invalid_argument("Invalid editor startup mode");
}

StartupMode parse_startup_mode(std::string_view value)
{
    if (value == "project_launcher")
        return StartupMode::ProjectLauncher;

    if (value == "open_last_project")
        return StartupMode::OpenLastProject;

    throw std::invalid_argument("Unknown editor startup mode");
}

using Json = nlohmann::json;

EditorWorkspacePreferences load_workspace(const Json& json)
{
    EditorWorkspacePreferences out;
    using namespace std::chrono;
    constexpr uint64_t max_budget = 1024ull * 1024 * 1024 * 1024;
    const auto assets = json.value("assets", Json::object());
    const auto budget = [&](const char* key, uint64_t fallback)
    {
        const auto bytes = assets.value(key, static_cast<int64_t>(fallback));
        return static_cast<uint64_t>(std::clamp<int64_t>(bytes, 1, max_budget));
    };
    const auto timeout = [&](const char* key, seconds fallback)
    {
        return seconds(std::clamp<int64_t>(assets.value(key, fallback.count()), 0, 3600));
    };

    auto& a = out.asset_budget;
    a.cpu_bytes = budget("cpu_bytes", a.cpu_bytes);
    a.gpu_bytes = budget("gpu_bytes", a.gpu_bytes);
    a.upload_bytes_per_update = budget("upload_bytes_per_update", a.upload_bytes_per_update);
    a.upload_chunk_bytes = budget("upload_chunk_bytes", a.upload_chunk_bytes);
    a.cpu_streaming_bytes = budget("cpu_streaming_bytes", a.cpu_streaming_bytes);
    a.cpu_idle = timeout("cpu_idle_seconds", a.cpu_idle);
    a.gpu_idle = timeout("gpu_idle_seconds", a.gpu_idle);
    a.minimum_idle = timeout("minimum_idle_seconds", a.minimum_idle);
    out.generate_thumbnails = assets.value("generate_thumbnails", out.generate_thumbnails);

    const auto camera = json.value("camera", Json::object());
    auto& c = out.camera;
    c.movement_speed = std::clamp(camera.value("movement_speed", c.movement_speed), 0.1f, 100.0f);
    c.boost_multiplier = std::clamp(camera.value("boost_multiplier", c.boost_multiplier), 1.0f, 10.0f);
    c.look_sensitivity = std::clamp(camera.value("look_sensitivity", c.look_sensitivity), 0.01f, 2.0f);
    c.orbit_sensitivity = std::clamp(camera.value("orbit_sensitivity", c.orbit_sensitivity), 0.01f, 2.0f);
    c.pan_sensitivity = std::clamp(camera.value("pan_sensitivity", c.pan_sensitivity), 0.01f, 10.0f);
    c.dolly_sensitivity = std::clamp(camera.value("dolly_sensitivity", c.dolly_sensitivity), 0.01f, 10.0f);

    const auto highlight = json.value("highlights", Json::object());
    auto& h = out.highlights;
    h.enabled = highlight.value("enabled", h.enabled);
    const auto depth = highlight.value("depth_mode", std::string("xray"));
    if (depth == "visible")
        h.depth_mode = HighlightDepthMode::Visible;
    else if (depth == "always")
        h.depth_mode = HighlightDepthMode::Always;
    h.line_thickness = std::clamp(highlight.value("line_thickness", h.line_thickness), 0.1f, 32.0f);
    h.outline_thickness = std::clamp(highlight.value("outline_thickness", h.outline_thickness), 0.1f, 32.0f);
    h.occluded_opacity = std::clamp(highlight.value("occluded_opacity", h.occluded_opacity), 0.0f, 1.0f);
    h.occluded_dashed = highlight.value("occluded_dashed", h.occluded_dashed);
    h.dash_length = std::clamp(highlight.value("dash_length", h.dash_length), 0.1f, 64.0f);
    h.gap_length = std::clamp(highlight.value("gap_length", h.gap_length), 0.1f, 64.0f);

    const auto snap = json.value("snapping", Json::object());
    out.gizmo_snapping = snap.value("enabled", out.gizmo_snapping);
    out.translation_snap = std::clamp(snap.value("translation", out.translation_snap), 0.001f, 100.0f);
    out.rotation_snap = std::clamp(snap.value("rotation", out.rotation_snap), 0.1f, 180.0f);
    out.scale_snap = std::clamp(snap.value("scale", out.scale_snap), 0.001f, 10.0f);
    return out;
}

Json save_workspace(const EditorWorkspacePreferences& settings)
{
    const auto& a = settings.asset_budget;
    const auto& c = settings.camera;
    const auto& h = settings.highlights;
    const auto depth_mode = h.depth_mode == HighlightDepthMode::Visible  ? "visible"
                            : h.depth_mode == HighlightDepthMode::Always ? "always"
                                                                         : "xray";
    return {{"assets",
             {{"cpu_bytes", a.cpu_bytes},
              {"gpu_bytes", a.gpu_bytes},
              {"upload_bytes_per_update", a.upload_bytes_per_update},
              {"upload_chunk_bytes", a.upload_chunk_bytes},
              {"cpu_streaming_bytes", a.cpu_streaming_bytes},
              {"cpu_idle_seconds", a.cpu_idle.count()},
              {"gpu_idle_seconds", a.gpu_idle.count()},
              {"minimum_idle_seconds", a.minimum_idle.count()},
              {"generate_thumbnails", settings.generate_thumbnails}}},
            {"camera",
             {{"movement_speed", c.movement_speed},
              {"boost_multiplier", c.boost_multiplier},
              {"look_sensitivity", c.look_sensitivity},
              {"orbit_sensitivity", c.orbit_sensitivity},
              {"pan_sensitivity", c.pan_sensitivity},
              {"dolly_sensitivity", c.dolly_sensitivity}}},
            {"highlights",
             {{"enabled", h.enabled},
              {"depth_mode", depth_mode},
              {"line_thickness", h.line_thickness},
              {"outline_thickness", h.outline_thickness},
              {"occluded_opacity", h.occluded_opacity},
              {"occluded_dashed", h.occluded_dashed},
              {"dash_length", h.dash_length},
              {"gap_length", h.gap_length}}},
            {"snapping",
             {{"enabled", settings.gizmo_snapping},
              {"translation", settings.translation_snap},
              {"rotation", settings.rotation_snap},
              {"scale", settings.scale_snap}}}};
}

} // namespace

omega::AssetBudget EditorSettingsSerializer::read_budget(const nlohmann::json& data)
{
    return load_workspace({{"assets", data}}).asset_budget;
}

nlohmann::json EditorSettingsSerializer::write_budget(const omega::AssetBudget& budget)
{
    auto data = save_workspace({.asset_budget = budget}).at("assets");
    data.erase("generate_thumbnails");
    return data;
}

EditorSettings EditorSettingsSerializer::load(const std::filesystem::path& file)
{
    const auto target = omega::require_absolute_path(file);
    const auto status = std::filesystem::symlink_status(target);

    if (status.type() == std::filesystem::file_type::not_found)
        return {};

    if (!std::filesystem::is_regular_file(status))
        throw std::runtime_error("Editor settings file is not a regular file");

    const auto contents = omega::read_text_file(target, max_file_size);

    try
    {
        const auto document = nlohmann::json::parse(contents);
        const auto& version = document.at("format_version");
        if (!version.is_number_integer() || version != format_version)
            throw std::runtime_error("Unsupported editor settings format version");

        EditorSettings settings{};
        settings.startup_mode = parse_startup_mode(document.at("startup_mode").get<std::string>());

        const auto& directory = document.at("default_project_directory");
        if (!directory.is_null())
        {
            settings.default_project_directory =
                omega::require_absolute_path(omega::path_from_utf8(directory.get<std::string>()));
        }

        if (const auto workspace = document.find("workspace"); workspace != document.end())
            settings.workspace = load_workspace(*workspace);

        return settings;
    }
    catch (const nlohmann::json::exception& error)
    {
        throw std::runtime_error(std::string("Invalid editor settings: ") + error.what());
    }
}

void EditorSettingsSerializer::save(const std::filesystem::path& file, const EditorSettings& settings)
{
    nlohmann::json document = {
        {"format_version", format_version},
        {"startup_mode", startup_mode_name(settings.startup_mode)},
        {"default_project_directory", nullptr},
        {"workspace", save_workspace(settings.workspace)},
    };

    if (settings.default_project_directory)
    {
        const auto path = omega::require_absolute_path(*settings.default_project_directory);
        document["default_project_directory"] = omega::path_to_utf8(path);
    }

    const auto target = omega::require_absolute_path(file);
    const std::string contents = document.dump(4) + '\n';

    if (contents.size() > max_file_size)
        throw std::runtime_error("Editor settings file exceeds the supported size");

    std::filesystem::create_directories(target.parent_path());

    omega::AtomicFileWriter writer(target);
    writer.stream() << contents;
    writer.commit();
}

} // namespace omega_editor
