#include <omega/project/assets/project_asset_system.hpp>
#include <omega/core/uuid.hpp>

#include <algorithm>
#include <functional>
#include <memory>
#include <stdexcept>
#include <unordered_set>
#include <utility>
#include <vector>

namespace omega
{

namespace
{

struct RetainedAsset
{
    const AssetSerializationEntry* serializer;
    ErasedHandle handle;
};

struct DetachedAsset
{
    PersistentAssetDesc desc;
    ErasedHandle handle;
    const AssetSerializationEntry* serializer;
    uint64_t revision;
};

std::unordered_set<PersistentAssetId> manifest_ids(const PersistentAssetRegistry& registry)
{
    std::unordered_set<PersistentAssetId> ids;
    for (const auto& [id, desc] : registry.entries())
        if (!desc.pending)
            ids.insert(id);
    return ids;
}

bool metadata_changed(const AssetRuntimeState& state, const PersistentAssetDesc& desc)
{
    if (state.name != desc.name)
        return true;
    for (auto it = state.metadata.begin(); it != state.metadata.end(); ++it)
        if (!desc.data.contains(it.key()) || desc.data.at(it.key()) != it.value())
            return true;
    return false;
}

// Validate the complete durable graph, including descriptors an adapter may have reused
std::vector<PersistentAssetId> dependency_order(const PersistentAssetRegistry& registry,
                                                const AssetSerializationRegistry& serializers)
{
    std::unordered_set<PersistentAssetId> active, complete;
    std::vector<PersistentAssetId> order;
    order.reserve(registry.entries().size());
    const std::function<void(const PersistentAssetId&)> visit = [&](const PersistentAssetId& id)
    {
        if (complete.contains(id))
            return;
        if (!active.insert(id).second)
            throw std::runtime_error("Cycle in persistent asset dependencies: " + id);
        const auto* desc = registry.find(id);
        if (!desc || desc->pending)
            throw std::invalid_argument("Missing persistent asset dependency: " + id);
        const auto& serializer = serializers.require(desc->type);
        for (const auto& dependency : serializer.dependencies(desc->data))
            visit(dependency);
        active.erase(id);
        complete.insert(id);
        order.push_back(id);
    };
    for (const auto& [id, desc] : registry.entries())
        if (!desc.pending)
            visit(id);
    return order;
}

} // namespace

ProjectAssetSystem::ProjectAssetSystem(const AssetSerializationRegistry& serializers) : m_serializers(serializers) {}

ProjectAssetSystem::~ProjectAssetSystem()
{
    for (const auto& [id, desc] : m_registry.entries())
        if (const auto handle = m_registry.find_handle(id))
            m_serializers.require(desc.type).release(*handle);
}

bool ProjectAssetSystem::is_open() const
{
    return !m_registry.directory().empty();
}
const PersistentAssetRegistry& ProjectAssetSystem::registry() const
{
    return m_registry;
}

void ProjectAssetSystem::open(const std::filesystem::path& directory)
{
    if (is_open())
        throw std::logic_error("A project asset registry is already open");

    PersistentAssetRegistry candidate;
    candidate.load(directory);

    const auto order = dependency_order(candidate, m_serializers);

    struct Created
    {
        const AssetSerializationEntry* serializer;
        ErasedHandle handle;
        bool retained = false;
    };
    std::vector<Created> created;
    created.reserve(order.size());
    try
    {
        for (const auto& id : order)
        {
            const auto& desc = *candidate.find(id);
            const auto& serializer = m_serializers.require(desc.type);
            const auto handle = serializer.restore(desc, candidate);
            created.push_back({&serializer, handle});
            if (handle.type != serializer.handle_type)
                throw std::runtime_error("Asset serializer restored an incompatible handle");
            if (!serializer.retain(handle))
                throw std::runtime_error("Failed to retain restored asset");
            created.back().retained = true;
            const auto state = serializer.inspect(handle);
            if (!state)
                throw std::runtime_error("Could not inspect restored asset");
            candidate.bind(id, handle, serializer, state->revision);
        }
        for (const auto& id : order)
        {
            const auto& desc = *candidate.find(id);
            m_serializers.require(desc.type).finalize(*candidate.find_handle(id), desc);
        }
        m_saved_ids = manifest_ids(candidate);
        m_registry = std::move(candidate);
    }
    catch (...)
    {
        for (auto it = created.rbegin(); it != created.rend(); ++it)
        {
            it->serializer->reset(it->handle);
            if (it->retained)
                it->serializer->release(it->handle);
            it->serializer->destroy(it->handle);
        }
        throw;
    }
}

PersistentAssetId ProjectAssetSystem::persist(ErasedHandle handle, std::string source_key)
{
    persist_assets(std::span{&handle, 1}, source_key);
    return *m_registry.find_id(handle);
}

void ProjectAssetSystem::persist(std::span<const ErasedHandle> handles, std::string source_key)
{
    persist_assets(handles, source_key);
}

bool ProjectAssetSystem::is_pending(ErasedHandle handle) const
{
    const auto* id = m_registry.find_id(handle);
    return id && m_registry.find(*id)->pending;
}

void ProjectAssetSystem::register_assets(std::span<const ErasedHandle> handles)
{
    if (!is_open())
        throw std::logic_error("No active project asset registry");
    auto candidate = m_registry;
    std::vector<RetainedAsset> retained;
    retained.reserve(handles.size());
    try
    {
        for (const auto handle : handles)
        {
            if (is_detached(handle))
                throw std::invalid_argument("Cannot register a deleted asset");
            if (candidate.find_id(handle))
                continue;
            const auto& serializer = m_serializers.require(handle.type);
            const auto state = serializer.inspect(handle);
            if (!state)
                throw std::invalid_argument("Invalid runtime asset");
            const auto id = generate_uuid();
            if (candidate.find(id))
                throw std::runtime_error("Asset UUID collision");
            candidate.put({.id = id,
                           .type = serializer.key,
                           .name = state->name,
                           .data = nlohmann::json::object(),
                           .pending = true});
            candidate.bind(id, handle, serializer, state->revision);
            if (!serializer.retain(handle))
                throw std::runtime_error("Could not retain project asset");
            retained.push_back({&serializer, handle});
        }
        m_registry = std::move(candidate);
    }
    catch (...)
    {
        for (auto it = retained.rbegin(); it != retained.rend(); ++it)
            it->serializer->release(it->handle);
        throw;
    }
}

void ProjectAssetSystem::rename(ErasedHandle handle, std::string name)
{
    if (!m_registry.find_id(handle) || name.find_first_not_of(" \t\r\n") == std::string::npos)
        throw std::invalid_argument("A project asset requires a non-empty name");
    if (!m_serializers.require(handle.type).rename(handle, std::move(name)))
        throw std::invalid_argument("Invalid runtime asset");
}

ProjectAssetSystem::SetMembership ProjectAssetSystem::membership_edit(AssetIds ids, CheckSceneUse check_scene_use)
{
    if (ids.empty())
        throw std::invalid_argument("Asset operation requires at least one asset");

    const std::unordered_set<PersistentAssetId> affected(ids.begin(), ids.end());
    if (affected.size() != ids.size())
        throw std::invalid_argument("Asset operation contains duplicate IDs");
    auto detached =
        std::shared_ptr<std::vector<DetachedAsset>>(new std::vector<DetachedAsset>,
                                                    [this](std::vector<DetachedAsset>* batch)
                                                    {
                                                        for (auto it = batch->rbegin(); it != batch->rend(); ++it)
                                                        {
                                                            it->serializer->reset(it->handle);
                                                            it->serializer->release(it->handle);
                                                            m_detached.at(it->handle) = true;
                                                        }
                                                        const bool collect = !batch->empty();
                                                        delete batch;
                                                        if (collect)
                                                            collect_detached_assets();
                                                    });
    return [this, ids = std::move(ids), affected, detached, check_scene_use = std::move(check_scene_use)](bool listed)
    {
        auto candidate = m_registry;
        if (listed)
        {
            if (detached->empty())
                return false;
            for (const auto& asset : *detached)
            {
                if (candidate.find(asset.desc.id))
                    throw std::runtime_error("An asset from history is already registered");
                candidate.put(asset.desc);
                candidate.bind(asset.desc.id, asset.handle, *asset.serializer, asset.revision);
            }
            m_registry = std::move(candidate);
            for (const auto& asset : *detached)
            {
                m_detached.erase(asset.handle);
                if (asset.serializer->set_listed)
                    asset.serializer->set_listed(asset.handle, true);
            }
            detached->clear();
            return true;
        }

        if (!detached->empty())
            return false;
        const auto dependencies = checked_detach_dependencies(ids, check_scene_use);

        std::vector<DetachedAsset> batch;
        std::unordered_set<PersistentAssetId> visiting, visited;
        const std::function<void(const PersistentAssetId&)> visit = [&](const auto& id)
        {
            if (visited.contains(id))
                return;
            if (!visiting.insert(id).second)
                throw std::runtime_error("Asset dependency cycle");
            const auto* desc = m_registry.find(id);
            const auto handle = m_registry.find_handle(id);
            if (!desc || !handle)
                throw std::runtime_error("Asset from history is unavailable");
            for (const auto& dependency : dependencies.at(id))
                if (affected.contains(dependency))
                    visit(dependency);
            visiting.erase(id);
            visited.insert(id);
            batch.push_back({*desc, *handle, &m_serializers.require(desc->type), m_registry.revision(id)});
            candidate.erase(id);
        };
        for (const auto& id : ids)
            visit(id);

        auto detached_handles = m_detached;
        for (const auto& asset : batch)
            detached_handles.emplace(asset.handle, false);

        m_registry = std::move(candidate);
        m_detached = std::move(detached_handles);
        *detached = std::move(batch);
        for (const auto& asset : *detached)
            if (asset.serializer->set_listed)
                asset.serializer->set_listed(asset.handle, false);
        return true;
    };
}

void ProjectAssetSystem::require_removable(std::span<const PersistentAssetId> ids,
                                           const CheckSceneUse& check_scene_use) const
{
    (void)checked_detach_dependencies(ids, check_scene_use);
}

ProjectAssetSystem::AssetDependencies
ProjectAssetSystem::checked_detach_dependencies(std::span<const PersistentAssetId> ids,
                                                const CheckSceneUse& check_scene_use) const
{
    const std::unordered_set<PersistentAssetId> affected(ids.begin(), ids.end());
    for (const auto& id : ids)
    {
        if (!m_registry.find_handle(id))
            throw std::runtime_error("Asset is unavailable");
    }
    if (check_scene_use)
        check_scene_use(ids);

    AssetDependencies dependencies;
    for (const auto& [id, desc] : m_registry.entries())
    {
        const auto& serializer = m_serializers.require(desc.type);
        auto& referenced = dependencies[id];
        const auto handle = m_registry.find_handle(id);
        const auto state = handle ? serializer.inspect(*handle) : std::nullopt;
        if (state)
        {
            // Capture live references, including unsaved edits, without replacing processed blobs
            AssetSerializationContext context{.write_asset = m_registry.reference_writer(),
                                              .create_blob = []() -> std::pair<PersistentAssetId, std::filesystem::path>
                                              {
                                                  throw std::logic_error(
                                                      "Reference inspection cannot write asset blobs");
                                              }};
            referenced = serializer.dependencies(serializer.capture(*handle, &desc, false, context));
        }
        else
            referenced = serializer.dependencies(desc.data);

        if (!affected.contains(id) && std::any_of(referenced.begin(), referenced.end(), [&](const auto& dependency)
                                                  { return affected.contains(dependency); }))
        {
            auto name = state ? state->name : desc.name;
            if (name.find_first_not_of(" \t\r\n") == std::string::npos)
                name = desc.type + (handle ? " #" + std::to_string(handle->index) : " (" + id + ")");
            throw std::runtime_error("Asset is referenced by " + name);
        }
    }
    return dependencies;
}

bool ProjectAssetSystem::is_detached(ErasedHandle handle) const
{
    return m_detached.contains(handle);
}

void ProjectAssetSystem::collect_detached_assets()
{
    bool progress;
    do
    {
        progress = std::erase_if(m_detached,
                                 [&](const auto& item)
                                 {
                                     const auto& [handle, retired] = item;
                                     if (!retired)
                                         return false;
                                     const auto& serializer = m_serializers.require(handle.type);
                                     serializer.destroy(handle);
                                     return !serializer.inspect(handle);
                                 }) != 0;
    } while (progress);
}

void ProjectAssetSystem::save()
{
    std::vector<ErasedHandle> handles;
    handles.reserve(m_registry.entries().size());
    for (const auto& [id, desc] : m_registry.entries())
    {
        const auto& serializer = m_serializers.require(desc.type);
        const auto handle = m_registry.find_handle(id);
        if (handle && serializer.inspect(*handle))
            handles.push_back(*handle);
        else if (!serializer.allow_unloaded || desc.pending)
            throw std::runtime_error("Cannot save unavailable project asset: " + id);
    }
    if (handles.empty())
    {
        auto saved_ids = manifest_ids(m_registry);
        m_registry.save();
        m_saved_ids = std::move(saved_ids);
    }
    else
        persist(handles);
}

bool ProjectAssetSystem::has_changes() const
{
    if (m_saved_ids.size() != m_registry.entries().size())
        return true;
    for (const auto& [id, desc] : m_registry.entries())
    {
        if (desc.pending || !m_saved_ids.contains(id))
            return true;
        const auto& serializer = m_serializers.require(desc.type);
        const auto handle = m_registry.find_handle(id);
        const auto state = handle ? serializer.inspect(*handle) : std::nullopt;
        if (!state)
        {
            if (!serializer.allow_unloaded)
                return true;
            continue;
        }
        if (state->revision != m_registry.revision(id) || metadata_changed(*state, desc))
            return true;
    }
    return false;
}

void ProjectAssetSystem::persist_assets(std::span<const ErasedHandle> handles, const std::string& source_key)
{
    if (!is_open())
        throw std::logic_error("No active project asset registry");
    if (handles.empty())
        return;

    auto candidate = m_registry;
    std::vector<RetainedAsset> retained;
    std::vector<std::filesystem::path> written;
    std::unordered_set<ErasedHandle, ErasedHandleHash> active, complete;

    const auto create_blob = [&]()
    {
        const auto blob = generate_uuid();
        const auto path = candidate.blob_path(blob);
        if (std::filesystem::exists(path) || std::find(written.begin(), written.end(), path) != written.end())
            throw std::runtime_error("Processed blob UUID collision");
        std::filesystem::create_directories(path.parent_path());
        written.push_back(path);
        return std::pair{blob, path};
    };
    const AssetReferenceWriter write = [&](ErasedHandle handle) -> PersistentAssetId
    {
        if (is_detached(handle))
            throw std::invalid_argument("Cannot persist a deleted asset");
        const auto* existing_id = candidate.find_id(handle);
        if (complete.contains(handle))
            return *existing_id;
        if (!active.insert(handle).second)
            throw std::runtime_error("Cycle in persistent asset dependencies");
        const bool existing = existing_id != nullptr;
        const auto id = existing ? *existing_id : generate_uuid();
        if (!existing && candidate.find(id))
            throw std::runtime_error("Asset UUID collision");
        const auto& serializer = m_serializers.require(handle.type);
        const auto state = serializer.inspect(handle);
        if (!state)
            throw std::invalid_argument("Cannot persist an invalid runtime asset");
        const auto* old = candidate.find(id);
        PersistentAssetDesc desc = old ? *old : PersistentAssetDesc{.id = id, .type = serializer.key};
        if (desc.type != serializer.key)
            throw std::logic_error("Inconsistent asset serialization type");
        const bool changed = !old || old->pending || candidate.revision(id) != state->revision;
        // Use the copied descriptor: recursive writes may update the candidate registry
        desc.data = serializer.capture(handle, old ? &desc : nullptr, changed, {write, create_blob});
        if (!desc.data.is_object() || !state->metadata.is_object())
            throw std::invalid_argument("Asset serializers must return object payloads and metadata");
        desc.data.update(state->metadata);
        desc.name = state->name;
        desc.pending = false;
        if (!source_key.empty() && handle == handles.front())
            desc.source_key = source_key;
        // Ensure the adapter did not emit an unresolved dependency
        for (const auto& dependency : serializer.dependencies(desc.data))
        {
            const auto* target = candidate.find(dependency);
            if (!target || target->pending)
                throw std::invalid_argument("Unpersisted asset dependency: " + dependency);
        }
        if (!existing)
        {
            retained.push_back({&serializer, handle});
            if (!serializer.retain(handle))
            {
                retained.pop_back();
                throw std::runtime_error("Failed to retain project asset");
            }
        }
        candidate.put(std::move(desc));
        candidate.bind(id, handle, serializer, state->revision);
        active.erase(handle);
        complete.insert(handle);
        return id;
    };
    try
    {
        for (const auto handle : handles)
            write(handle);
        (void)dependency_order(candidate, m_serializers);
        auto saved_ids = manifest_ids(candidate);
        candidate.save();
        m_registry = std::move(candidate);
        m_saved_ids = std::move(saved_ids);
    }
    catch (...)
    {
        for (auto it = retained.rbegin(); it != retained.rend(); ++it)
            it->serializer->release(it->handle);
        for (const auto& path : written)
        {
            std::error_code error;
            std::filesystem::remove(path, error);
        }
        throw;
    }
}

} // namespace omega
