#include <omega_serialization/asset/persistent_asset_registry.hpp>
#include <omega_serialization/json/json_value.hpp>

#include <omega/core/filesystem/atomic_file_writer.hpp>
#include <omega/core/filesystem/file_io.hpp>
#include <omega/core/filesystem/path.hpp>
#include <omega/core/uuid.hpp>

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

void require_id(const PersistentAssetId& id)
{
    if (!is_canonical_uuid(id) || id == nil_uuid)
        throw std::invalid_argument("Invalid persistent asset UUID: " + id);
}

} // namespace

void PersistentAssetRegistry::load(const std::filesystem::path& directory)
{
    PersistentAssetRegistry candidate;
    candidate.m_directory = require_absolute_path(directory);

    if (!std::filesystem::is_directory(candidate.m_directory))
        throw std::runtime_error("Persistent asset directory does not exist");

    const auto path = candidate.m_directory / "registry.json";
    if (std::filesystem::exists(path))
    {
        const auto document = parse_json_document(read_text_file(path, max_registry_size));
        if (!document.at("format_version").is_number_integer() || document.at("format_version") != version)
            throw std::runtime_error("Unsupported persistent asset registry version");

        const auto& assets = document.at("assets");
        if (!assets.is_array())
            throw std::runtime_error("Invalid persistent asset registry");

        for (const auto& value : assets)
        {
            PersistentAssetDesc desc{
                .id = value.at("id").get<PersistentAssetId>(),
                .type = value.at("type").get<std::string>(),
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

void PersistentAssetRegistry::save() const
{
    if (m_directory.empty())
        throw std::logic_error("Persistent asset registry is not open");

    Json assets = Json::array();
    for (const auto& [id, desc] : m_entries)
    {
        if (desc.pending)
            continue;
        assets.push_back({
            {"id", id},
            {"type", desc.type},
            {"name", desc.name},
            {"source_key", desc.source_key},
            {"data", desc.data},
        });
    }

    const auto contents = Json{{"format_version", version}, {"assets", std::move(assets)}}.dump(4) + '\n';
    if (contents.size() > max_registry_size)
        throw std::runtime_error("Persistent asset registry exceeds the supported size");

    AtomicFileWriter writer(m_directory / "registry.json");
    writer.stream() << contents;
    writer.commit();
}

const std::filesystem::path& PersistentAssetRegistry::directory() const
{
    return m_directory;
}

const std::map<PersistentAssetId, PersistentAssetDesc>& PersistentAssetRegistry::entries() const
{
    return m_entries;
}

const PersistentAssetDesc* PersistentAssetRegistry::find(const PersistentAssetId& id) const
{
    const auto it = m_entries.find(id);
    return it == m_entries.end() ? nullptr : &it->second;
}

const PersistentAssetDesc* PersistentAssetRegistry::find_source(std::string_view key) const
{
    if (!key.empty())
    {
        for (const auto& [_, entry] : m_entries)
            if (entry.source_key == key)
                return &entry;
    }
    return nullptr;
}

void PersistentAssetRegistry::put(PersistentAssetDesc desc)
{
    require_id(desc.id);
    if (!desc.data.is_object())
        throw std::invalid_argument("Persistent asset data must be an object");

    validate_json_payload(desc.data);

    if (const auto* old = find(desc.id); old && old->type != desc.type)
        throw std::invalid_argument("Cannot change a persistent asset type");

    if (const auto* old = find_source(desc.source_key); old && old->id != desc.id)
        throw std::invalid_argument("Duplicate persistent asset source key");

    if (desc.type.empty())
        throw std::invalid_argument("Persistent asset type cannot be empty");

    const auto id = desc.id;
    m_entries.insert_or_assign(id, std::move(desc));
}

void PersistentAssetRegistry::erase(const PersistentAssetId& id)
{
    if (const auto handle = find_handle(id))
        m_ids.erase(*handle);
    m_bindings.erase(id);
    m_entries.erase(id);
}

void PersistentAssetRegistry::bind(const PersistentAssetId& id, ErasedHandle handle, const PersistentAssetType& type,
                                   uint64_t revision)
{
    const auto* desc = find(id);
    if (!desc || desc->type != type.key || handle.type != type.handle_type || handle.type == typeid(void) ||
        handle.index == std::numeric_limits<uint32_t>::max())
        throw std::invalid_argument("Invalid persistent asset binding: " + id);

    if (const auto* existing = find_id(handle); existing && *existing != id)
        throw std::invalid_argument("Runtime asset already has a persistent identity");

    if (const auto existing = find_handle(id); existing && *existing != handle)
        throw std::invalid_argument("Persistent asset already has a runtime identity");

    m_bindings.insert_or_assign(id, Binding{handle, revision});
    m_ids.insert_or_assign(handle, id);
}

const PersistentAssetId* PersistentAssetRegistry::find_id(ErasedHandle handle) const
{
    const auto it = m_ids.find(handle);
    return it == m_ids.end() ? nullptr : &it->second;
}

std::optional<ErasedHandle> PersistentAssetRegistry::find_handle(const PersistentAssetId& id) const
{
    const auto it = m_bindings.find(id);
    return it == m_bindings.end() ? std::nullopt : std::optional<ErasedHandle>{it->second.handle};
}

uint64_t PersistentAssetRegistry::revision(const PersistentAssetId& id) const
{
    return m_bindings.at(id).revision;
}

AssetReferenceWriter PersistentAssetRegistry::reference_writer() const
{
    return [this](ErasedHandle handle) -> PersistentAssetId
    {
        const auto* id = find_id(handle);
        if (!id)
            throw std::invalid_argument("Asset has no persistent identity");

        return *id;
    };
}

AssetReferenceReader PersistentAssetRegistry::reference_reader() const
{
    return [this](const PersistentAssetId& id)
    {
        const auto handle = find_handle(id);
        if (!handle)
            throw std::invalid_argument("Unresolved persistent asset: " + id);

        return *handle;
    };
}

std::filesystem::path PersistentAssetRegistry::blob_path(const PersistentAssetId& blob_id) const
{
    require_id(blob_id);
    return m_directory / "Processed" / (blob_id + ".bin");
}

} // namespace omega
