#ifndef OMEGA_COMPONENT_CACHE_HPP
#define OMEGA_COMPONENT_CACHE_HPP

#include <omega_ecs/component/component_event.hpp>
#include <omega_ecs/entity/entity.hpp>

#include <unordered_map>
#include <vector>

namespace omega
{

template <typename T, typename TData> class ComponentCache
{
  public:
    void clear();

    void set(Entity entity, TData data);
    void invalidate(Entity entity);

    const TData* get(Entity entity) const;

    void process_events(const std::vector<ComponentEvent<T>>& events);

  private:
    std::unordered_map<Entity, TData, EntityHash> m_entries;
};

} // namespace omega

#include "component_cache.tpp"

#endif // OMEGA_COMPONENT_CACHE_HPP
