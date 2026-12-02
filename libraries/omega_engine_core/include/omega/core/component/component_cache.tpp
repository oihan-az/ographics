#ifndef OMEGA_COMPONENT_CACHE_TPP
#define OMEGA_COMPONENT_CACHE_TPP

#include <utility>

namespace omega
{

template <typename T, typename TData> 
void ComponentCache<T, TData>::clear()
{
    m_entries.clear();
}

template <typename T, typename TData> 
void ComponentCache<T, TData>::set(Entity entity, TData data)
{
    m_entries.insert_or_assign(entity, std::move(data));
}

template <typename T, typename TData> 
void ComponentCache<T, TData>::invalidate(Entity entity)
{
    m_entries.erase(entity);
}

template <typename T, typename TData> 
const TData* ComponentCache<T, TData>::get(Entity entity) const
{
    const auto it = m_entries.find(entity);

    return it != m_entries.end() ? &it->second : nullptr;
}

template <typename T, typename TData>
void ComponentCache<T, TData>::process_events(const std::vector<ComponentEvent<T>>& events)
{
    for (const auto& event : events)
    {
        switch (event.type)
        {
        case ComponentEventType::Added:
        case ComponentEventType::Modified:
        case ComponentEventType::Removed:
        {
            invalidate(event.entity);
            break;
        }
        }
    }
}

} // namespace omega

#endif // OMEGA_COMPONENT_CACHE_TPP