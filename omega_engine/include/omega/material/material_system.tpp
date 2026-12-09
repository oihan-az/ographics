#ifndef OMEGA_MATERIAL_SYSTEM_TPP
#define OMEGA_MATERIAL_SYSTEM_TPP

#include <utility>

namespace omega
{

template <typename T> 
MaterialPool<T>& MaterialSystem::get_or_create_pool()
{
    const std::type_index type = typeid(T);
    auto it = m_pools.find(type);
    if (it == m_pools.end())
    {
        it = m_pools.emplace(type, std::make_unique<MaterialPool<T>>()).first;
    }

    return *static_cast<MaterialPool<T>*>(it->second.get());
}

template <typename T> 
MaterialPool<T>* MaterialSystem::find_pool()
{
    const auto it = m_pools.find(std::type_index(typeid(T)));
    if (it == m_pools.end())
        return nullptr;

    return static_cast<MaterialPool<T>*>(it->second.get());
}

template <typename T> 
const MaterialPool<T>* MaterialSystem::find_pool() const
{
    const auto it = m_pools.find(std::type_index(typeid(T)));
    if (it == m_pools.end())
        return nullptr;

    return static_cast<const MaterialPool<T>*>(it->second.get());
}

template <typename T> 
MaterialHandle<T> MaterialSystem::create(T material)
{
    const MaterialHandle<T> handle = get_or_create_pool<T>().create(std::move(material));

    if (handle.is_valid())
    {
        ++m_revision;
        m_events.publish(MaterialEvent<T>{MaterialEventType::Created, handle});
    }

    return handle;
}

template <typename T> 
T* MaterialSystem::get(MaterialHandle<T> handle)
{
    auto* pool = find_pool<T>();
    return pool ? pool->get(handle) : nullptr;
}

template <typename T> 
const T* MaterialSystem::get(MaterialHandle<T> handle) const
{
    const auto* pool = find_pool<T>();
    return pool ? pool->get(handle) : nullptr;
}

template <typename T> 
bool MaterialSystem::has(MaterialHandle<T> handle) const
{
    return get(handle) != nullptr;
}

template <typename T> 
bool MaterialSystem::destroy(MaterialHandle<T> handle)
{
    auto* pool = find_pool<T>();
    if (!pool || !pool->destroy(handle))
        return false;

    ++m_revision;
    m_events.publish(MaterialEvent<T>{MaterialEventType::Destroyed, handle});

    return true;
}

template <typename T>
bool MaterialSystem::mark_dirty(MaterialHandle<T> handle)
{
    if (!has(handle))
        return false;

    ++m_revision;
    m_events.publish(MaterialEvent<T>{MaterialEventType::Modified, handle});

    return true;
}

template <typename T, typename TFunction>
void MaterialSystem::for_each(TFunction&& function) const
{
    const auto* pool = find_pool<T>();
    if (pool)
        pool->for_each(std::forward<TFunction>(function));
}

} // namespace omega

#endif // OMEGA_MATERIAL_SYSTEM_TPP