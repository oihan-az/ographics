#ifndef OMEGA_COMPONENT_STORAGE_TPP
#define OMEGA_COMPONENT_STORAGE_TPP

#include <omega/core/event/event_system.hpp>

#include <utility>

namespace omega
{

template <typename T> ComponentStorage<T>::ComponentStorage(EventSystem& events) : m_events(events) {}

template <typename T> bool ComponentStorage<T>::add(Entity entity, T component)
{
    if (contains_requested(entity))
        return false;

    const uint64_t request_id = ++s_next_request_id;
    PendingChange change{request_id, std::optional<T>{std::move(component)}};

    m_pending.insert_or_assign(entity, std::move(change));
    m_events.publish(ComponentStructuralRequestEvent{entity, typeid(T), request_id});

    return true;
}

template <typename T> bool ComponentStorage<T>::remove(Entity entity)
{
    if (!contains_requested(entity))
        return false;

    // If the component only exists as a pending addition,
    // cancel it without touching committed storage
    if (!m_set.contains(entity))
    {
        m_pending.erase(entity);
        return true;
    }

    const uint64_t request_id = ++s_next_request_id;
    PendingChange change{request_id, std::nullopt};

    m_pending.insert_or_assign(entity, std::move(change));
    m_events.publish(ComponentStructuralRequestEvent{entity, typeid(T), request_id});

    return true;
}

template <typename T> bool ComponentStorage<T>::add_committed(Entity entity, T component)
{
    if (m_set.contains(entity))
        return false;

    m_set.insert(entity, std::move(component));
    m_events.publish_current(ComponentEvent<T>{ComponentEventType::Added, entity});

    return true;
}

template <typename T> bool ComponentStorage<T>::remove_committed(Entity entity)
{
    if (!m_set.contains(entity))
        return false;

    const SparseSetSwapInfo<Entity> swap_info = m_set.erase(entity);
    m_events.publish_current(ComponentEvent<T>{ComponentEventType::Removed, entity, swap_info});

    return true;
}

template <typename T> bool ComponentStorage<T>::mark_dirty(Entity entity, ComponentModifiedOrigin origin)
{
    if (!m_set.contains(entity))
        return false;

    ComponentEvent<T> event{ComponentEventType::Modified, entity};

    event.origin = origin;

    m_events.publish(event);

    return true;
}

template <typename T> bool ComponentStorage<T>::contains(Entity entity) const
{
    return m_set.contains(entity);
};

template <typename T> bool ComponentStorage<T>::contains_requested(Entity entity) const
{
    const auto it = m_pending.find(entity);
    if (it != m_pending.end())
        return it->second.component.has_value();

    return m_set.contains(entity);
}

template <typename T> const std::type_info& ComponentStorage<T>::component_type() const
{
    return typeid(T);
}

template <typename T> void* ComponentStorage<T>::get_component(Entity entity)
{
    return get(entity);
}

template <typename T> uint32_t ComponentStorage<T>::get_index(Entity entity) const
{
    return m_set.get_dense_index(entity);
}

template <typename T> T* ComponentStorage<T>::get(Entity entity)
{
    return m_set.get(entity);
}

template <typename T> const T* ComponentStorage<T>::get(Entity entity) const
{
    return m_set.get(entity);
}

template <typename T> T* ComponentStorage<T>::get_pending(Entity entity)
{
    const auto it = m_pending.find(entity);
    if (it == m_pending.end() || !it->second.component)
        return nullptr;

    return &*it->second.component;
}

template <typename T> const T* ComponentStorage<T>::get_pending(Entity entity) const
{
    const auto it = m_pending.find(entity);
    if (it == m_pending.end() || !it->second.component)
        return nullptr;

    return &*it->second.component;
}

template <typename T> bool ComponentStorage<T>::has_pending_changes() const
{
    return !m_pending.empty();
}

template <typename T> uint32_t ComponentStorage<T>::size() const
{
    return m_set.size();
}

template <typename T> Entity ComponentStorage<T>::entity_at(uint32_t index) const
{
    return m_set.key_at(index);
}

template <typename T> std::vector<Entity> ComponentStorage<T>::entities() const
{
    std::vector<Entity> result;
    result.reserve(m_set.size());

    for (uint32_t i = 0; i < m_set.size(); ++i)
        result.push_back(m_set.key_at(i));

    return result;
}

template <typename T> void ComponentStorage<T>::commit_pending(Entity entity, uint64_t request_id, bool entity_alive)
{
    const auto it = m_pending.find(entity);
    if (it == m_pending.end())
        return;

    // Ignore cancelled or superseded requests
    if (it->second.request_id != request_id)
        return;

    PendingChange change = std::move(it->second);
    m_pending.erase(it);

    if (!entity_alive)
        return;

    // Pending removal
    if (!change.component)
    {
        remove_committed(entity);
        return;
    }

    // Remove followed by add means replacement
    if (m_set.contains(entity))
        remove_committed(entity);

    add_committed(entity, std::move(*change.component));
}

template <typename T> void ComponentStorage<T>::remove_destroyed(Entity entity)
{
    // Cancel any uncommitted component changes
    m_pending.erase(entity);

    // Remove the committed component immediately
    remove_committed(entity);
}

template <typename T> template <typename TVisitor> void ComponentStorage<T>::for_each(TVisitor&& visit) const
{
    const auto& data = m_set.get_dense_data();

    for (uint32_t i = 0; i < m_set.size(); ++i)
        visit(m_set.key_at(i), data[i]);
}

} // namespace omega

#endif // OMEGA_COMPONENT_STORAGE_TPP
