#include <omega/project/assets/project_asset_system.hpp>

#include <omega/asset_serializer/serializers/model_serializer.hpp>
#include <omega/asset_serializer/serializers/opaque_material_serializer.hpp>
#include <omega/asset_serializer/serializers/pbr_opaque_material_serializer.hpp>
#include <omega/core/uuid.hpp>
#include <omega/graphics/assets/graphics_asset_system.hpp>
#include <omega/graphics/assets/loading/processed_asset_store.hpp>
#include <omega/model/model_system.hpp>

#include <functional>
#include <stdexcept>
#include <unordered_set>
#include <utility>
#include <vector>

namespace omega
{

namespace
{

template <typename T> T as_handle(AssetId id)
{
    return {id.index, id.generation};
}

const char* policy_key(ResidencyPolicy policy)
{
    switch (policy)
    {
    case ResidencyPolicy::OnDemand:
        return "on_demand";
    case ResidencyPolicy::KeepMinimum:
        return "keep_minimum";
    case ResidencyPolicy::Pinned:
        return "pinned";
    }
    throw std::invalid_argument("Unknown asset residency policy");
}

ResidencyPolicy read_policy(const ProjectAssetDesc& desc)
{
    const auto value = desc.data.at("policy").get<std::string>();
    if (value == "on_demand")
        return ResidencyPolicy::OnDemand;
    if (value == "keep_minimum")
        return ResidencyPolicy::KeepMinimum;
    if (value == "pinned")
        return ResidencyPolicy::Pinned;

    throw std::invalid_argument("Unknown project asset residency policy");
}

} // namespace

ProjectAssetSystem::ProjectAssetSystem(GraphicsAssetSystem& assets) : m_assets(assets) {}

ProjectAssetSystem::~ProjectAssetSystem()
{
    for (const auto& [id, desc] : m_registry.entries())
    {
        if (desc.type != ProjectAssetType::Model)
            if (const auto handle = m_registry.find_handle(id))
                m_assets.release(*handle);
    }
}

bool ProjectAssetSystem::is_open() const
{
    return !m_registry.directory().empty();
}

const ProjectAssetRegistry& ProjectAssetSystem::registry() const
{
    return m_registry;
}

void ProjectAssetSystem::open(const std::filesystem::path& directory, ModelSystem& models)
{
    if (is_open())
        throw std::logic_error("A project asset registry is already open");

    ProjectAssetRegistry candidate;
    candidate.load(directory);

    // Restore streamable assets before materials, then restore models
    // Each phase resolves only already registered asset types
    std::vector<AssetId> created;
    std::vector<ModelHandle> created_models;
    created.reserve(candidate.entries().size());
    created_models.reserve(candidate.entries().size());

    try
    {
        for (const auto type : {ProjectAssetType::Mesh, ProjectAssetType::Texture, ProjectAssetType::OpaqueMaterial,
                                ProjectAssetType::PbrOpaqueMaterial, ProjectAssetType::Model})
        {
            for (const auto& [id, desc] : candidate.entries())
            {
                if (desc.type != type)
                    continue;

                if (type == ProjectAssetType::Model)
                {
                    auto model = deserialize_model(desc.data, candidate);
                    model.name = desc.name;
                    const auto handle = models.register_model(std::move(model));
                    created_models.push_back(handle);
                    candidate.bind(id, AssetId::from(handle));
                    continue;
                }

                // Pinning is applied only once the entire registry has been restored
                // This allows created records to be destroyed on rollback
                const auto policy = read_policy(desc);
                AssetOptions options{desc.name, ResidencyPolicy::OnDemand};
                AssetId handle;
                switch (type)
                {
                case ProjectAssetType::Mesh:
                {
                    auto mesh = ProcessedAssetStore::open_mesh(
                        candidate.blob_path(desc.data.at("blob").get<PersistentAssetId>()));
                    handle = AssetId::from(m_assets.create(std::move(mesh.metadata), std::move(mesh.source), options));
                    break;
                }
                case ProjectAssetType::Texture:
                {
                    auto texture = ProcessedAssetStore::open_texture(
                        candidate.blob_path(desc.data.at("blob").get<PersistentAssetId>()));
                    handle =
                        AssetId::from(m_assets.create(std::move(texture.metadata), std::move(texture.source), options));
                    break;
                }
                case ProjectAssetType::OpaqueMaterial:
                    handle = AssetId::from(m_assets.create(deserialize_opaque_material(desc.data, candidate), options));
                    break;
                case ProjectAssetType::PbrOpaqueMaterial:
                    handle =
                        AssetId::from(m_assets.create(deserialize_pbr_opaque_material(desc.data, candidate), options));
                    break;
                default:
                    throw std::logic_error("Unsupported project asset type");
                }

                created.push_back(handle);
                if (!m_assets.retain(handle))
                    throw std::runtime_error("Failed to retain project asset");
                candidate.bind(id, handle, m_assets.inspect(handle)->revision);
                // The value was validated before creating the runtime record
                (void)policy;
            }
        }

        for (const auto& [id, desc] : candidate.entries())
        {
            if (desc.type != ProjectAssetType::Model &&
                !m_assets.set_policy(*candidate.find_handle(id), read_policy(desc)))
                throw std::runtime_error("Could not restore project asset residency policy");
        }

        m_registry = std::move(candidate);
    }
    catch (...)
    {
        for (auto it = created_models.rbegin(); it != created_models.rend(); ++it)
            models.unload(*it);

        for (auto it = created.rbegin(); it != created.rend(); ++it)
        {
            m_assets.set_policy(*it, ResidencyPolicy::OnDemand);
            m_assets.release(*it);
            m_assets.destroy(*it);
        }
        throw;
    }
}

PersistentAssetId ProjectAssetSystem::persist(AssetId handle, ModelSystem& models, std::string source_key)
{
    persist_assets(std::span{&handle, 1}, models, source_key);
    return *m_registry.find_id(handle);
}

void ProjectAssetSystem::persist(std::span<const AssetId> handles, ModelSystem& models)
{
    persist_assets(handles, models, {});
}

void ProjectAssetSystem::save(ModelSystem& models)
{
    std::vector<AssetId> handles;
    handles.reserve(m_registry.entries().size());
    for (const auto& [id, desc] : m_registry.entries())
    {
        if (const auto handle = m_registry.find_handle(id))
        {
            // An unloaded model retains its durable descriptor
            if (desc.type != ProjectAssetType::Model || models.is_valid(as_handle<ModelHandle>(*handle)))
                handles.push_back(*handle);
        }
    }
    persist(handles, models);
}

bool ProjectAssetSystem::has_changes() const
{
    for (const auto& [id, desc] : m_registry.entries())
    {
        if (desc.type == ProjectAssetType::Model)
            continue;

        const auto handle = m_registry.find_handle(id);
        const auto* info = handle ? m_assets.inspect(*handle) : nullptr;
        if (!info || info->revision != m_registry.revision(id) || info->options.name != desc.name ||
            desc.data.at("policy") != policy_key(info->options.policy))
            return true;
    }

    return false;
}

void ProjectAssetSystem::persist_assets(std::span<const AssetId> handles, ModelSystem& models,
                                        const std::string& source_key)
{
    if (!is_open())
        throw std::logic_error("No active project asset registry");

    if (handles.empty())
        return;

    ProjectAssetRegistry candidate = m_registry;
    std::filesystem::create_directories(candidate.directory() / "Processed");

    std::vector<AssetId> retained;
    std::vector<std::filesystem::path> written;
    std::unordered_set<AssetId, AssetIdHash> active;
    std::unordered_set<AssetId, AssetIdHash> complete;

    const AssetReferenceWriter write = [&](AssetId handle) -> PersistentAssetId
    {
        const auto* existing_id = candidate.find_id(handle);
        const auto id = existing_id ? *existing_id : generate_uuid();
        if (complete.contains(handle))
            return id;
        if (!active.insert(handle).second)
            throw std::runtime_error("Cycle in persistent asset dependencies");

        const auto type = project_asset_type(handle);
        const auto* old = candidate.find(id);
        ProjectAssetDesc desc = old ? *old : ProjectAssetDesc{.id = id, .type = type, .name = {}, .source_key = {}};

        uint64_t revision = 0;
        if (type == ProjectAssetType::Model)
        {
            const auto* model = models.get(as_handle<ModelHandle>(handle));
            if (!model)
                throw std::invalid_argument("Cannot persist an invalid model");

            desc.name = model->name;
            desc.data = serialize_model(*model, write);

            if (!source_key.empty() && handle == handles.front())
                desc.source_key = source_key;
        }
        else
        {
            const auto* info = m_assets.inspect(handle);
            if (!info)
                throw std::invalid_argument("Cannot persist an invalid graphics asset");

            desc.name = info->options.name;
            revision = info->revision;

            switch (type)
            {
            case ProjectAssetType::Mesh:
            case ProjectAssetType::Texture:
                // Never overwrite an existing blob: old range readers may still reference it
                if (!old || candidate.revision(id) != revision)
                {
                    const auto blob = generate_uuid();
                    const auto path = candidate.blob_path(blob);
                    if (std::filesystem::exists(path))
                        throw std::runtime_error("Processed blob UUID collision");
                    written.push_back(path);
                    if (type == ProjectAssetType::Mesh)
                        ProcessedAssetStore::save(path, m_assets.snapshot(as_handle<MeshHandle>(handle)));
                    else
                        ProcessedAssetStore::save(path, m_assets.snapshot(as_handle<TextureHandle>(handle)));
                    desc.data = {{"blob", blob}};
                }
                break;
            case ProjectAssetType::OpaqueMaterial:
            {
                const auto* material = m_assets.get(as_handle<MaterialHandle<OpaqueMaterial>>(handle));
                if (!material)
                    throw std::invalid_argument("Invalid opaque material");
                desc.data = serialize_opaque_material(*material, write);
                break;
            }
            case ProjectAssetType::PbrOpaqueMaterial:
            {
                const auto* material = m_assets.get(as_handle<MaterialHandle<PbrOpaqueMaterial>>(handle));
                if (!material)
                    throw std::invalid_argument("Invalid PBR material");
                desc.data = serialize_pbr_opaque_material(*material, write);
                break;
            }
            default:
                throw std::logic_error("Unsupported project asset type");
            }
            desc.data["policy"] = policy_key(info->options.policy);

            if (!existing_id)
            {
                retained.push_back(handle);
                if (!m_assets.retain(handle))
                {
                    retained.pop_back();
                    throw std::runtime_error("Failed to retain project asset");
                }
            }
        }

        candidate.put(std::move(desc));
        candidate.bind(id, handle, revision);
        active.erase(handle);
        complete.insert(handle);
        return id;
    };

    try
    {
        for (const auto handle : handles)
            write(handle);

        // Publish the manifest only after every referenced blob was written
        candidate.save();
        m_registry = std::move(candidate);
    }
    catch (...)
    {
        for (const auto handle : retained)
            m_assets.release(handle);

        for (const auto& path : written)
        {
            std::error_code error;
            std::filesystem::remove(path, error);
        }
        throw;
    }
}

} // namespace omega
