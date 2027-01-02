#ifndef OMEGA_COMPONENT_SYSTEM_TPP
#define OMEGA_COMPONENT_SYSTEM_TPP

#include <omega/core/event/event_system.hpp>

#include <algorithm>
#include <functional>
#include <type_traits>
#include <utility>

namespace omega
{

template <typename T> ComponentStorage<T>& ComponentSystem::get_storage()
{
    std::type_index type = typeid(T);

    auto it = m_storages.find(type);
    if (it != m_storages.end())
        return *static_cast<ComponentStorage<T>*>(it->second.get());

    auto storage = std::make_unique<ComponentStorage<T>>(m_events);
    ComponentStorage<T>& reference = *storage;

    m_storages.emplace(type, std::move(storage));

    // Automatically register the component and its dependencies
    register_component_type<T>();

    return reference;
}

template <typename T> bool ComponentSystem::remove_storage()
{
    if (!has_storage<T>())
        return false;

    const auto& storage = get_storage<T>();
    if (storage.size() != 0 || storage.has_pending_changes())
        return false;

    return m_storages.erase(std::type_index(typeid(T))) > 0;
}

template <typename T> bool ComponentSystem::has_storage() const
{
    return m_storages.contains(std::type_index(typeid(T)));
}

template <typename T> bool ComponentSystem::add(Entity entity, T component)
{
    if (!m_entities.is_valid(entity))
        return false;

    // Creates the storage and registers dependencies if needed
    auto& storage = get_storage<T>();
    if (storage.contains_requested(entity))
        return false;

    const std::type_index component_type = typeid(T);

    // Validate alternative dependencies before requesting changes
    if (!m_dependency_graph.unsatisfied_alternatives(component_type, entity).empty())
        return false;

    const auto order = m_dependency_graph.dependency_order(component_type);

    // Track newly added dependencies for rollback
    std::vector<std::type_index> added;

    const auto rollback = [&]()
    {
        for (auto it = added.rbegin(); it != added.rend(); ++it)
            m_dependency_graph.find(*it)->operations.remove(entity);
    };

    for (const auto& type : order)
    {
        if (type == component_type)
            continue;

        const auto* node = m_dependency_graph.find(type);

        // Alternative requirements do not have component storage
        if (node->alternative)
            continue;

        if (node->operations.has(entity))
            continue;

        if (!node->operations.ensure(entity))
        {
            rollback();
            return false;
        }

        added.push_back(type);
    }

    if (storage.add(entity, std::move(component)))
        return true;

    rollback();

    return false;
}

template <typename T> bool ComponentSystem::remove(Entity entity)
{
    if (!has_requested<T>(entity))
        return false;

    const std::type_index component_type = typeid(T);
    const auto order = m_dependency_graph.removal_order(component_type, entity);
    for (const auto& type : order)
    {
        if (type == component_type)
            continue;

        const auto* node = m_dependency_graph.find(type);

        if (node->operations.has(entity))
            node->operations.remove(entity);
    }

    return get_storage<T>().remove(entity);
}

template <typename T> bool ComponentSystem::mark_dirty(Entity entity, ComponentModifiedOrigin origin)
{
    if (!m_entities.is_valid(entity))
        return false;

    if (!has<T>(entity))
        return false;

    if (!get_storage<T>().mark_dirty(entity, origin))
        return false;

    const std::type_index component_type = typeid(T);
    const auto order = m_dependency_graph.removal_order(component_type);
    for (auto it = order.rbegin(); it != order.rend(); ++it)
    {
        if (*it == component_type)
            continue;

        const auto* node = m_dependency_graph.find(*it);
        if (node->alternative)
            continue;

        node->operations.mark_dirty(entity, origin);
    }

    return true;
}

template <typename T> bool ComponentSystem::has(Entity entity) const
{
    auto it = m_storages.find(std::type_index(typeid(T)));
    if (it == m_storages.end())
        return false;

    const auto* storage = static_cast<const ComponentStorage<T>*>(it->second.get());
    return storage->contains(entity);
}

template <typename T> bool ComponentSystem::has_derived(Entity entity) const
{
    const auto it = m_derived_components.find(std::type_index(typeid(T)));
    if (it == m_derived_components.end())
        return false;

    for (const auto& access : it->second)
    {
        if (access.get_const(entity))
            return true;
    }

    return false;
}

template <typename T> T* ComponentSystem::get(Entity entity)
{
    if (!has_storage<T>())
        return nullptr;

    return get_storage<T>().get(entity);
}

template <typename T> const T* ComponentSystem::get(Entity entity) const
{
    auto it = m_storages.find(std::type_index(typeid(T)));
    if (it == m_storages.end())
        return nullptr;

    const auto* storage = static_cast<const ComponentStorage<T>*>(it->second.get());
    return storage->get(entity);
}

template <typename T> std::vector<T*> ComponentSystem::get_derived(Entity entity)
{
    std::vector<T*> result;
    const auto it = m_derived_components.find(std::type_index(typeid(T)));
    if (it == m_derived_components.end())
        return result;

    for (const auto& access : it->second)
    {
        if (void* component = access.get(entity))
            result.push_back(static_cast<T*>(component));
    }

    return result;
}

template <typename T> std::vector<const T*> ComponentSystem::get_derived(Entity entity) const
{
    std::vector<const T*> result;
    const auto it = m_derived_components.find(std::type_index(typeid(T)));
    if (it == m_derived_components.end())
        return result;

    for (const auto& access : it->second)
    {
        if (const void* component = access.get_const(entity))
            result.push_back(static_cast<const T*>(component));
    }

    return result;
}

template <typename TBase, typename TVisitor> void ComponentSystem::for_each_derived(TVisitor&& visit) const
{
    const auto it = m_derived_components.find(typeid(TBase));
    if (it == m_derived_components.end())
        return;

    const DerivedVisitor dispatch = [&](Entity entity, const void* base)
    {
        visit(entity, *static_cast<const TBase*>(base));
    };

    for (const auto& access : it->second)
    {
        const auto storage = m_storages.find(access.type);

        if (storage != m_storages.end())
            access.visit(*storage->second, dispatch);
    }
}

template <typename T> std::vector<Entity> ComponentSystem::entities_with() const
{
    auto it = m_storages.find(std::type_index(typeid(T)));
    if (it == m_storages.end())
        return {};

    const auto* storage = static_cast<const ComponentStorage<T>*>(it->second.get());

    return storage->entities();
}

template <typename T> bool ComponentSystem::has_requested(Entity entity) const
{
    const auto it = m_storages.find(std::type_index(typeid(T)));
    if (it == m_storages.end())
        return false;

    const auto* storage = static_cast<const ComponentStorage<T>*>(it->second.get());
    return storage->contains_requested(entity);
}

template <typename T> bool ComponentSystem::has_requested_derived(Entity entity) const
{
    const auto* node = m_dependency_graph.find(std::type_index(typeid(AnyDerived<T>)));
    if (!node)
        return false;

    for (const auto& provider : node->dependencies)
    {
        const auto* provider_node = m_dependency_graph.find(provider);
        if (provider_node->operations.has(entity))
            return true;
    }

    return false;
}

template <typename T> T* ComponentSystem::get_pending(Entity entity)
{
    if (!has_storage<T>())
        return nullptr;

    return get_storage<T>().get_pending(entity);
}

template <typename T> const T* ComponentSystem::get_pending(Entity entity) const
{
    const auto it = m_storages.find(std::type_index(typeid(T)));
    if (it == m_storages.end())
        return nullptr;

    const auto* storage = static_cast<const ComponentStorage<T>*>(it->second.get());
    return storage->get_pending(entity);
}

template <typename T> void ComponentSystem::register_component_type()
{
    const ComponentDependencyGraph::Type type = typeid(T);
    if (m_dependency_graph.is_registered(type))
        return;

    ComponentDependencyGraph::Operations operations;
    operations.has = [this](Entity entity)
    {
        return has_requested<T>(entity);
    };
    operations.ensure = [this](Entity entity)
    {
        if (has_requested<T>(entity))
            return true;

        return get_storage<T>().add(entity, T{});
    };
    operations.remove = [this](Entity entity)
    {
        if (!has_requested<T>(entity))
            return false;

        return get_storage<T>().remove(entity);
    };
    operations.mark_dirty = [this](Entity entity, ComponentModifiedOrigin origin)
    {
        if (!has<T>(entity))
            return false;

        return get_storage<T>().mark_dirty(entity, origin);
    };

    m_dependency_graph.register_type(type, std::move(operations));

    register_bases<T>(typename ComponentBases<T>::Types{});
    register_dependencies<T>(typename ComponentTraits<T>::Dependencies{});
}

template <typename T, typename TDependency> void ComponentSystem::register_dependency()
{
    if constexpr (IsAnyDerived<TDependency>::value)
    {
        using Base = typename IsAnyDerived<TDependency>::Base;
        register_alternative<Base>();
    }
    else
    {
        get_storage<TDependency>();
    }

    m_dependency_graph.add_dependency(std::type_index(typeid(T)), std::type_index(typeid(TDependency)));
}

template <typename T, typename... TDependencies> void ComponentSystem::register_dependencies(TypeList<TDependencies...>)
{
    (register_dependency<T, TDependencies>(), ...);
}

template <typename TBase> void ComponentSystem::register_alternative()
{
    const std::type_index type = typeid(AnyDerived<TBase>);
    if (m_dependency_graph.is_registered(type))
        return;

    m_dependency_graph.register_type(type, {}, true);
}

template <typename T, typename TBase> void ComponentSystem::register_base()
{
    static_assert(std::is_base_of_v<TBase, T>);
    static_assert(!std::is_same_v<TBase, T>);
    static_assert(std::is_convertible_v<T*, TBase*>);

    register_alternative<TBase>();

    m_dependency_graph.add_dependency(std::type_index(typeid(AnyDerived<TBase>)), std::type_index(typeid(T)));

    DerivedComponentAccess access{
        std::type_index(typeid(T)),

        [this](Entity entity) -> void* { return static_cast<TBase*>(get<T>(entity)); },

        [this](Entity entity) -> const void* { return static_cast<const TBase*>(std::as_const(*this).get<T>(entity)); },

        [](const IComponentStorage& storage, const DerivedVisitor& visit)
        {
            static_cast<const ComponentStorage<T>&>(storage).for_each(
                [&](Entity entity, const T& component) { visit(entity, static_cast<const TBase*>(&component)); });
        }};

    m_derived_components[std::type_index(typeid(TBase))].push_back(std::move(access));
}

template <typename T, typename... TBases> void ComponentSystem::register_bases(TypeList<TBases...>)
{
    (register_base<T, TBases>(), ...);
}

} // namespace omega

#endif // OMEGA_COMPONENT_SYSTEM_TPP
