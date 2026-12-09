#ifndef OMEGA_MATERIAL_USAGE_TPP
#define OMEGA_MATERIAL_USAGE_TPP

#include <omega/material/material_system.hpp>
#include <omega/material/material_traits.hpp>

#include <utility>

namespace omega
{

template <typename T>
void MaterialUsage::MaterialUsageStorage<T>::visit_roots(MaterialUsage& usage, const MaterialSystem& materials) const
{
    for (const auto& [handle, count] : references)
        usage.visit_material(handle, materials);
}

template <typename T>
void MaterialUsage::visit_material(MaterialHandle<T> handle, const MaterialSystem& materials)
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

    MaterialTraits<T>::visit_materials(*material, [&](auto dependency)
    {
        visit_material(dependency, materials);
    });
}

template <typename T>
MaterialUsage::MaterialUsageStorage<T>& MaterialUsage::get_or_create_storage()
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
const MaterialUsage::MaterialUsageStorage<T>* MaterialUsage::find_storage() const
{
    const auto it = m_storages.find(std::type_index(typeid(T)));

    if (it == m_storages.end())
        return nullptr;

    return static_cast<const MaterialUsageStorage<T>*>(it->second.get());
}

template <typename T>
void MaterialUsage::retain_root(MaterialHandle<T> handle)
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
bool MaterialUsage::release_root(MaterialHandle<T> handle)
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
uint32_t MaterialUsage::root_reference_count(MaterialHandle<T> handle) const
{
    const auto* storage = find_storage<T>();

    if (!storage)
        return 0;

    const auto it = storage->references.find(handle);

    return it != storage->references.end() ? it->second : 0u;
}

template <typename T>
const MaterialUsage::RootReferences<T>& MaterialUsage::root_references() const
{
    static const RootReferences<T> empty;

    const auto* storage = find_storage<T>();

    return storage ? storage->references : empty;
}

template <typename T>
const MaterialUsage::ActiveMaterials<T>& MaterialUsage::active_materials() const
{
    static const ActiveMaterials<T> empty;

    const auto* storage = find_storage<T>();

    return storage ? storage->active : empty;
}

template <typename T>
bool MaterialUsage::is_active(MaterialHandle<T> handle) const
{
    return active_materials<T>().contains(handle);
}

} // namespace omega

#endif // OMEGA_MATERIAL_USAGE_TPP