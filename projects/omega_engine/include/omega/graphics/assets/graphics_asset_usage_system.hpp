#ifndef OMEGA_GRAPHICS_ASSET_USAGE_SYSTEM_HPP
#define OMEGA_GRAPHICS_ASSET_USAGE_SYSTEM_HPP

#include <omega/graphics/assets/graphics_asset_system.hpp>
#include <omega_ecs/component/component_system.hpp>
#include <omega_ecs/component/component_event.hpp>
#include <omega/core/event/event_system.hpp>
#include <omega_ecs/entity/entity.hpp>

namespace omega
{

class GraphicsAssetUsageSystem
{
  public:
    GraphicsAssetUsageSystem(ComponentSystem& components, EventSystem& events, GraphicsAssetSystem& assets)
        : m_components(components), m_events(events), m_assets(assets)
    {
    }
    ~GraphicsAssetUsageSystem();
    template <typename T, typename TVisitor> void register_component(TVisitor visitor);
    void update();
    void clear();
    void hold_until_update(ErasedHandle);

  private:
    struct Tracker
    {
        std::function<void()> update;
        std::function<void()> clear;
    };
    ComponentSystem& m_components;
    EventSystem& m_events;
    GraphicsAssetSystem& m_assets;
    std::unordered_map<std::type_index, Tracker> m_trackers;
    std::unordered_set<ErasedHandle, ErasedHandleHash> m_pending;
};

} // namespace omega

#include <omega/graphics/assets/graphics_asset_usage_system.tpp>

#endif // OMEGA_GRAPHICS_ASSET_USAGE_SYSTEM_HPP
