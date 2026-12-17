#include <omega_editor/settings/editor_settings_serializer.hpp>

#include <omega/core/filesystem/atomic_file_writer.hpp>
#include <omega/core/filesystem/file_io.hpp>
#include <omega/core/filesystem/path.hpp>

#include <nlohmann/json.hpp>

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

} // namespace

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
