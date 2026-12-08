#ifndef OMEGA_MATERIAL_USAGE_SYSTEM_TPP
#define OMEGA_MATERIAL_USAGE_SYSTEM_TPP

#include <omega/core/component/component_system.hpp>
#include <omega/core/component/component_event.hpp>
#include <omega/core/event/event_system.hpp>
#include <omega/material/material_system.hpp>
#include <omega/material/material_traits.hpp>

#include <type_traits>
#include <utility>

namespace omega
{

template <typename T>
void MaterialUsageSystem::MaterialUsageStorage<T>::visit_roots(MaterialUsageSystem& system, const MaterialSystem& materials) const
{
    for (const auto& [handle, count] : references)
        system.visit_material(handle, materials);
}

template <typename T>
void MaterialUsageSystem::visit_material(MaterialHandle<T> handle, const MaterialSystem& materials)
{
    if (!handle.is_valid())
        return;

    const T* material = materials.get(handle);
    if (!material)
        return;

    auto& storage = get_or_create_storage<T>();

    // A material and its dependencies only need to be visited once
    if (!storage.active.insert(handle).second)
        return;

    MaterialTraits<T>::visit_materials(*material, [&](auto dependency) { visit_material(dependency, materials); });
}

template <typename T>
MaterialUsageSystem::MaterialUsageStorage<T>& MaterialUsageSystem::get_or_create_storage()
{
    const std::type_index type = typeid(T);

    auto it = m_storages.find(type);
    if (it == m_storages.end())
    {
        it = m_storages.emplace(type, std::make_unique<MaterialUsageStorage<T>>()).first;
    }

    return *static_cast<MaterialUsageStorage<T>*>(it->second.get());
}

template <typename T>
const MaterialUsageSystem::MaterialUsageStorage<T>* MaterialUsageSystem::find_storage() const
{
    const auto it = m_storages.find(std::type_index(typeid(T)));

    if (it == m_storages.end())
        return nullptr;

    return static_cast<const MaterialUsageStorage<T>*>(it->second.get());
}

template <typename T>
void MaterialUsageSystem::retain_root(MaterialHandle<T> handle)
{
    if (!handle.is_valid())
        return;

    auto& references = get_or_create_storage<T>().references;

    auto [it, inserted] = references.try_emplace(handle, 0u);

    ++it->second;

    if (inserted)
        ++m_root_revision;
}

template <typename T>
bool MaterialUsageSystem::release_root(MaterialHandle<T> handle)
{
    const auto storage_it = m_storages.find(std::type_index(typeid(T)));

    if (storage_it == m_storages.end())
        return false;

    auto& references = static_cast<MaterialUsageStorage<T>*>(storage_it->second.get())->references;

    const auto it = references.find(handle);

    if (it == references.end())
        return false;

    --it->second;

    if (it->second == 0)
    {
        references.erase(it);
        ++m_root_revision;
    }

    return true;
}

template <typename T>
uint32_t MaterialUsageSystem::root_reference_count(MaterialHandle<T> handle) const
{
    const auto* storage = find_storage<T>();

    if (!storage)
        return 0;

    const auto it = storage->references.find(handle);

    return it != storage->references.end() ? it->second : 0u;
}

template <typename T>
const MaterialUsageSystem::RootReferences<T>& MaterialUsageSystem::root_references() const
{
    static const RootReferences<T> empty;

    const auto* storage = find_storage<T>();

    return storage ? storage->references : empty;
}

template <typename T>
void MaterialUsageSystem::register_renderable()
{
    if (!m_registered_renderables.insert(typeid(T)).second)
        return;

    using Handle = std::remove_cvref_t<decltype(std::declval<T>().material)>;

    m_trackers.emplace_back(
        [initialized = false,
         tracked = std::unordered_map<Entity, Handle, EntityHash>{}]
        (MaterialUsageSystem& system) mutable
        {
            auto& components = system.m_components;
            auto& events = system.m_events;

            const auto synchronize = [&](Entity entity)
            {
                const T* renderable = components.get<T>(entity);

                const Handle next = renderable ? renderable->material : Handle{};

                const auto it = tracked.find(entity);

                if (it != tracked.end() && it->second == next)
                    return;

                // Retain the new material before releasing the previous one
                if (next.is_valid())
                    system.retain_root(next);

                if (it != tracked.end())
                {
                    system.release_root(it->second);
                    tracked.erase(it);
                }

                if (next.is_valid())
                    tracked.emplace(entity, next);
            };

            // Initial synchronization for existing renderables
            if (!initialized)
            {
                for (Entity entity : components.entities_with<T>())
                    synchronize(entity);

                initialized = true;
                return;
            }

            // Incremental synchronization
            const auto& changes = events.get_queue<ComponentEvent<T>>().get_events();

            std::unordered_set<Entity, EntityHash> dirty;

            for (const auto& event : changes)
                dirty.insert(event.entity);

            for (Entity entity : dirty)
                synchronize(entity);
        });
}

template <typename T>
const MaterialUsageSystem::ActiveMaterials<T>& MaterialUsageSystem::active_materials() const
{
    static const ActiveMaterials<T> empty;

    const auto* storage = find_storage<T>();
    return storage ? storage->active : empty;
}

template <typename T>
bool MaterialUsageSystem::is_active(MaterialHandle<T> handle) const
{
    return active_materials<T>().contains(handle);
}

} // namespace omega

#endif // OMEGA_MATERIAL_USAGE_SYSTEM_TPP