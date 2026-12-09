#ifndef OMEGA_MATERIAL_USAGE_SYSTEM_HPP
#define OMEGA_MATERIAL_USAGE_SYSTEM_HPP

#include <omega/material/material_usage.hpp>

#include <functional>
#include <typeindex>
#include <unordered_set>
#include <vector>

namespace omega
{

class ComponentSystem;
class EventSystem;

class MaterialUsageSystem : public MaterialUsage
{
  public:
    MaterialUsageSystem(ComponentSystem& components, EventSystem& events);

    template <typename T> void register_renderable();

    void update(const MaterialSystem& materials);

  private:
    ComponentSystem& m_components;
    EventSystem& m_events;

    std::unordered_set<std::type_index> m_registered_renderables;

    std::vector<std::function<void(MaterialUsageSystem&)>> m_trackers;
};

} // namespace omega

#include <omega/material/material_usage_system.tpp>

#endif // OMEGA_MATERIAL_USAGE_SYSTEM_HPP