#include <omega/project/assets/project_asset_registry.hpp>
#include <omega/serialization/json_value.hpp>

#include <omega/core/filesystem/atomic_file_writer.hpp>
#include <omega/core/filesystem/file_io.hpp>
#include <omega/core/filesystem/path.hpp>
#include <omega/core/uuid.hpp>
#include <omega/material/materials/pbr_opaque_material.hpp>
#include <omega/mesh/mesh_handle.hpp>
#include <omega/model/model_handle.hpp>
#include <omega/texture/texture_handle.hpp>

#include <limits>
#include <stdexcept>
#include <utility>

namespace omega
{

namespace
{

constexpr uint32_t version = 1;
constexpr size_t max_registry_size = 128 * 1024 * 1024;

using Json = nlohmann::json;

const char* type_key(ProjectAssetType type)
{
    switch (type)
    {
    case ProjectAssetType::Mesh:
        return "mesh";
    case ProjectAssetType::Texture:
        return "texture";
    case ProjectAssetType::OpaqueMaterial:
        return "opaque_material";
    case ProjectAssetType::PbrOpaqueMaterial:
        return "pbr_opaque_material";
    case ProjectAssetType::Model:
        return "model";
    }
    throw std::invalid_argument("Unknown project asset type");
}

ProjectAssetType parse_type(const std::string& value)
{
    for (const auto type : {ProjectAssetType::Mesh, ProjectAssetType::Texture, ProjectAssetType::OpaqueMaterial,
                            ProjectAssetType::PbrOpaqueMaterial, ProjectAssetType::Model})
    {
        if (value == type_key(type))
            return type;
    }
    throw std::invalid_argument("Unknown project asset type: " + value);
}

void require_id(const PersistentAssetId& id)
{
    if (!is_canonical_uuid(id) || id == nil_uuid)
        throw std::invalid_argument("Invalid persistent asset UUID: " + id);
}

} // namespace

ProjectAssetType project_asset_type(AssetId handle)
{
    if (handle.type == typeid(MeshHandle))
        return ProjectAssetType::Mesh;
    if (handle.type == typeid(TextureHandle))
        return ProjectAssetType::Texture;
    if (handle.type == typeid(MaterialHandle<OpaqueMaterial>))
        return ProjectAssetType::OpaqueMaterial;
    if (handle.type == typeid(MaterialHandle<PbrOpaqueMaterial>))
        return ProjectAssetType::PbrOpaqueMaterial;
    if (handle.type == typeid(ModelHandle))
        return ProjectAssetType::Model;

    throw std::invalid_argument("Unsupported project asset handle type");
}

void ProjectAssetRegistry::load(const std::filesystem::path& directory)
{
    ProjectAssetRegistry candidate;
    candidate.m_directory = require_absolute_path(directory);

    if (!std::filesystem::is_directory(candidate.m_directory))
        throw std::runtime_error("Project asset directory does not exist");

    const auto path = candidate.m_directory / "registry.json";
    if (std::filesystem::exists(path))
    {
        const auto document = parse_json_document(read_text_file(path, max_registry_size));
        if (!document.at("format_version").is_number_integer() || document.at("format_version") != version)
            throw std::runtime_error("Unsupported project asset registry version");

        const auto& assets = document.at("assets");
        if (!assets.is_array())
            throw std::runtime_error("Invalid project asset registry");

        for (const auto& value : assets)
        {
            ProjectAssetDesc desc{
                .id = value.at("id").get<PersistentAssetId>(),
                .type = parse_type(value.at("type").get<std::string>()),
                .name = value.at("name").get<std::string>(),
                .source_key = value.at("source_key").get<std::string>(),
                .data = value.at("data"),
            };
            if (candidate.find(desc.id))
                throw std::runtime_error("Duplicate persistent asset UUID");
            candidate.put(std::move(desc));
        }
    }

    *this = std::move(candidate);
}

void ProjectAssetRegistry::save() const
{
    if (m_directory.empty())
        throw std::logic_error("Project asset registry is not open");

    Json assets = Json::array();
    for (const auto& [id, desc] : m_entries)
    {
        if (desc.pending)
            continue;
        assets.push_back({
            {"id", id},
            {"type", type_key(desc.type)},
            {"name", desc.name},
            {"source_key", desc.source_key},
            {"data", desc.data},
        });
    }

    const auto contents = Json{{"format_version", version}, {"assets", std::move(assets)}}.dump(4) + '\n';
    if (contents.size() > max_registry_size)
        throw std::runtime_error("Project asset registry exceeds the supported size");

    AtomicFileWriter writer(m_directory / "registry.json");
    writer.stream() << contents;
    writer.commit();
}

const std::filesystem::path& ProjectAssetRegistry::directory() const
{
    return m_directory;
}

const std::map<PersistentAssetId, ProjectAssetDesc>& ProjectAssetRegistry::entries() const
{
    return m_entries;
}

const ProjectAssetDesc* ProjectAssetRegistry::find(const PersistentAssetId& id) const
{
    const auto it = m_entries.find(id);
    return it == m_entries.end() ? nullptr : &it->second;
}

const ProjectAssetDesc* ProjectAssetRegistry::find_source(std::string_view key) const
{
    if (!key.empty())
    {
        for (const auto& [_, entry] : m_entries)
            if (entry.source_key == key)
                return &entry;
    }
    return nullptr;
}

void ProjectAssetRegistry::put(ProjectAssetDesc desc)
{
    require_id(desc.id);
    if (!desc.data.is_object())
        throw std::invalid_argument("Project asset data must be an object");

    validate_json_payload(desc.data);

    if (const auto* old = find(desc.id); old && old->type != desc.type)
        throw std::invalid_argument("Cannot change a persistent asset type");

    if (const auto* old = find_source(desc.source_key); old && old->id != desc.id)
        throw std::invalid_argument("Duplicate project asset source key");

    if (desc.type == ProjectAssetType::Mesh || desc.type == ProjectAssetType::Texture)
        require_id(desc.data.at("blob").get<PersistentAssetId>());

    const auto id = desc.id;
    m_entries.insert_or_assign(id, std::move(desc));
}

void ProjectAssetRegistry::bind(const PersistentAssetId& id, AssetId handle, uint64_t revision)
{
    const auto* desc = find(id);
    if (!desc || desc->type != project_asset_type(handle) || handle.index == std::numeric_limits<uint32_t>::max())
        throw std::invalid_argument("Invalid project asset binding: " + id);

    if (const auto* existing = find_id(handle); existing && *existing != id)
        throw std::invalid_argument("Runtime asset already has a persistent identity");

    if (const auto existing = find_handle(id); existing && *existing != handle)
        throw std::invalid_argument("Persistent asset already has a runtime identity");

    m_bindings.insert_or_assign(id, Binding{handle, revision});
    m_ids.insert_or_assign(handle, id);
}

const PersistentAssetId* ProjectAssetRegistry::find_id(AssetId handle) const
{
    const auto it = m_ids.find(handle);
    return it == m_ids.end() ? nullptr : &it->second;
}

std::optional<AssetId> ProjectAssetRegistry::find_handle(const PersistentAssetId& id) const
{
    const auto it = m_bindings.find(id);
    return it == m_bindings.end() ? std::nullopt : std::optional<AssetId>{it->second.handle};
}

uint64_t ProjectAssetRegistry::revision(const PersistentAssetId& id) const
{
    return m_bindings.at(id).revision;
}

std::filesystem::path ProjectAssetRegistry::blob_path(const PersistentAssetId& blob_id) const
{
    require_id(blob_id);
    return m_directory / "Processed" / (blob_id + ".bin");
}

} // namespace omega
