#ifndef OMEGA_COMPONENT_STORAGE_HPP
#define OMEGA_COMPONENT_STORAGE_HPP

#include <omega_ecs/component/component_event.hpp>
#include <omega/core/container/sparse_set.hpp>
#include <omega_ecs/entity/entity.hpp>
#include <omega_ecs/entity/entity_indexer.hpp>

#include <cstdint>
#include <optional>
#include <typeinfo>
#include <unordered_map>
#include <vector>
#include <typeindex>

namespace omega
{

class EventSystem;

struct ComponentStructuralRequestEvent
{
    Entity entity;
    std::type_index component_type;
    uint64_t request_id;
};

class IComponentStorage
{
  public:
    virtual ~IComponentStorage() = default;

    virtual bool remove(Entity entity) = 0;
    virtual bool contains(Entity entity) const = 0;

    virtual void commit_pending(Entity entity, uint64_t request_id, bool entity_alive) = 0;

    virtual void remove_destroyed(Entity entity) = 0;

    virtual const std::type_info& component_type() const = 0;
    virtual void* get_component(Entity entity) = 0;
};

template <typename T> class ComponentStorage : public IComponentStorage
{
  public:
    ComponentStorage(EventSystem& events);

    // Request structural changes
    bool add(Entity entity, T component);
    bool remove(Entity entity) override;
    bool mark_dirty(Entity entity, ComponentModifiedOrigin origin = ComponentModifiedOrigin::Direct);

    // Committed state
    bool contains(Entity entity) const override;

    uint32_t get_index(Entity entity) const;

    T* get(Entity entity);
    const T* get(Entity entity) const;

    uint32_t size() const;

    template <typename TVisitor> void for_each(TVisitor&& visit) const;

    Entity entity_at(uint32_t index) const;
    std::vector<Entity> entities() const;

    // Pending state
    bool contains_requested(Entity entity) const;
    bool has_pending_changes() const;

    T* get_pending(Entity entity);
    const T* get_pending(Entity entity) const;

    // Commit structural changes
    void commit_pending(Entity entity, uint64_t request_id, bool entity_alive) override;

    void remove_destroyed(Entity entity) override;

    const std::type_info& component_type() const override;
    void* get_component(Entity entity) override;

  private:
    struct PendingChange
    {
        uint64_t request_id;
        std::optional<T> component;
    };

    bool add_committed(Entity entity, T component);
    bool remove_committed(Entity entity);

    SparseSetContainer<T, Entity> m_set;

    std::unordered_map<Entity, PendingChange, EntityHash> m_pending;

    inline static uint64_t s_next_request_id = 0;

    EventSystem& m_events;
};

} // namespace omega

#include "component_storage.tpp"

#endif // OMEGA_COMPONENT_STORAGE_HPP
