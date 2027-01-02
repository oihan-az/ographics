#ifndef OMEGA_COMPONENT_SYSTEM_HPP
#define OMEGA_COMPONENT_SYSTEM_HPP

#include <omega_ecs/component/component_storage.hpp>
#include <omega_ecs/component/component_traits.hpp>
#include <omega_ecs/component/component_dependency_graph.hpp>
#include <omega/core/event/event_system.hpp>
#include <omega_ecs/entity/entity_system.hpp>

#include <typeindex>
#include <memory>
#include <unordered_map>
#include <vector>
#include <functional>

namespace omega
{

class ComponentSystem
{
  public:
    ComponentSystem(EventSystem& events, EntitySystem& entities);

    void update();

    std::unordered_map<std::type_index, std::unique_ptr<IComponentStorage>>& storages();
    const std::unordered_map<std::type_index, std::unique_ptr<IComponentStorage>>& storages() const;
    const ComponentDependencyGraph& dependency_graph() const;

    template <typename T> ComponentStorage<T>& get_storage();
    template <typename T> bool remove_storage();
    template <typename T> bool has_storage() const;

    template <typename T> bool add(Entity entity, T component);
    template <typename T> bool remove(Entity entity);
    template <typename T>
    bool mark_dirty(Entity entity, ComponentModifiedOrigin origin = ComponentModifiedOrigin::Direct);
    template <typename T> bool has(Entity entity) const;
    template <typename T> bool has_derived(Entity entity) const;

    template <typename T> T* get(Entity entity);
    template <typename T> const T* get(Entity entity) const;
    template <typename T> std::vector<T*> get_derived(Entity entity);
    template <typename T> std::vector<const T*> get_derived(Entity entity) const;

    template <typename T> std::vector<Entity> entities_with() const;

    template <typename T> bool has_requested(Entity entity) const;
    template <typename T> bool has_requested_derived(Entity entity) const;

    template <typename T> T* get_pending(Entity entity);
    template <typename T> const T* get_pending(Entity entity) const;

    template <typename TBase, typename TVisitor> void for_each_derived(TVisitor&& visit) const;

  private:
    std::unordered_map<std::type_index, std::unique_ptr<IComponentStorage>> m_storages;

    template <typename T> void register_component_type();
    template <typename T, typename TDependency> void register_dependency();
    template <typename T, typename... TDependencies> void register_dependencies(TypeList<TDependencies...>);
    ComponentDependencyGraph m_dependency_graph;

    using DerivedVisitor = std::function<void(Entity, const void*)>;

    struct DerivedComponentAccess
    {
        std::type_index type;

        std::function<void*(Entity)> get;
        std::function<const void*(Entity)> get_const;

        void (*visit)(const IComponentStorage&, const DerivedVisitor&);
    };

    std::unordered_map<std::type_index, std::vector<DerivedComponentAccess>> m_derived_components;
    template <typename T, typename... TBases> void register_bases(TypeList<TBases...>);
    template <typename T, typename TBase> void register_base();
    template <typename TBase> void register_alternative();

    EventSystem& m_events;
    EntitySystem& m_entities;
};

} // namespace omega

#include "component_system.tpp"

#endif // OMEGA_COMPONENT_SYSTEM_HPP
