#include <omega_project/project_serializer.hpp>

#include <omega/core/filesystem/atomic_file_writer.hpp>
#include <omega/core/filesystem/file_io.hpp>
#include <omega/core/filesystem/path.hpp>
#include <omega/core/uuid.hpp>

#include "project_validation.hpp"

#include <nlohmann/json.hpp>

#include <cstddef>
#include <cstdint>
#include <stdexcept>

namespace omega
{

namespace
{

constexpr uint32_t format_version = 1;
constexpr size_t max_manifest_size = 1024 * 1024;

void validate_desc(const ProjectDesc& desc)
{
    if (!is_canonical_uuid(desc.id) || desc.id == nil_uuid)
        throw std::invalid_argument("Invalid project identifier");

    validate_portable_filename(desc.name);
    project_detail::validate_startup_scene(desc.startup_scene);

    if (desc.initial_scene_template &&
        (desc.initial_scene_template->empty() || desc.initial_scene_template->size() > 128))
        throw std::invalid_argument("Invalid initial scene template identifier");
}

} // namespace

ProjectDesc ProjectSerializer::load(const std::filesystem::path& manifest_path)
{
    project_detail::validate_manifest_path(manifest_path);

    const auto contents = read_text_file(manifest_path, max_manifest_size);

    try
    {
        const auto document = nlohmann::json::parse(contents);

        const auto& version = document.at("format_version");
        if (!version.is_number_integer() || version != format_version)
            throw std::runtime_error("Unsupported project manifest version");

        ProjectDesc desc{};
        desc.id = document.at("id").get<std::string>();
        desc.name = document.at("name").get<std::string>();

        const auto& startup_scene = document.at("startup_scene");
        if (!startup_scene.is_null())
        {
            const auto value = startup_scene.get<std::string>();
            if (value.find('\\') != std::string::npos)
                throw std::invalid_argument("Serialized startup scene must use forward slashes");

            desc.startup_scene = path_from_utf8(value);
        }

        // Older version-one manifests do not contain this optional field
        if (document.contains("initial_scene_template") && !document.at("initial_scene_template").is_null())
            desc.initial_scene_template = document.at("initial_scene_template").get<std::string>();

        validate_desc(desc);

        return desc;
    }
    catch (const nlohmann::json::exception& error)
    {
        throw std::runtime_error(std::string("Invalid project manifest: ") + error.what());
    }
}

void ProjectSerializer::save(const std::filesystem::path& manifest_path, const ProjectDesc& desc)
{
    project_detail::validate_manifest_path(manifest_path);
    validate_desc(desc);

    nlohmann::json document = {
        {"format_version", format_version},  {"id", desc.id}, {"name", desc.name}, {"startup_scene", nullptr},
        {"initial_scene_template", nullptr},
    };

    if (desc.startup_scene)
        document["startup_scene"] = path_to_utf8(*desc.startup_scene);

    if (desc.initial_scene_template)
        document["initial_scene_template"] = *desc.initial_scene_template;

    const std::string contents = document.dump(4) + '\n';
    if (contents.size() > max_manifest_size)
        throw std::runtime_error("Project manifest exceeds the supported size");

    AtomicFileWriter writer(manifest_path);
    writer.stream() << contents;
    writer.commit();
}

} // namespace omega
