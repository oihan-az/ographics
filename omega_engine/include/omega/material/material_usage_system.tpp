#ifndef OMEGA_MATERIAL_USAGE_SYSTEM_TPP
#define OMEGA_MATERIAL_USAGE_SYSTEM_TPP

#include <omega/core/component/component_event.hpp>
#include <omega/core/component/component_system.hpp>
#include <omega/core/event/event_system.hpp>

#include <type_traits>
#include <unordered_map>
#include <unordered_set>
#include <utility>

namespace omega
{

template <typename T> 
void MaterialUsageSystem::register_renderable()
{
    if (!m_registered_renderables.insert(typeid(T)).second)
        return;

    using Handle = std::remove_cvref_t<decltype(std::declval<T>().material)>;

    m_trackers.emplace_back(
        [initialized = false,
         tracked = std::unordered_map<Entity, Handle, EntityHash>{}](MaterialUsageSystem& system) mutable
        {
            auto& components = system.m_components;
            auto& events = system.m_events;

            const auto synchronize = [&](Entity entity)
            {
                const T* renderable = components.get<T>(entity);
                const Handle next = renderable ? renderable->material : Handle{};

                const auto it = tracked.find(entity);

                if (it != tracked.end() && it->second == next)
                    return;

                // Retain the new material before releasing the previous one
                if (next.is_valid())
                    system.retain_root(next);

                if (it != tracked.end())
                {
                    system.release_root(it->second);
                    tracked.erase(it);
                }

                if (next.is_valid())
                    tracked.emplace(entity, next);
            };

            // Initial synchronization for existing renderables
            if (!initialized)
            {
                for (Entity entity : components.entities_with<T>())
                    synchronize(entity);

                initialized = true;
                return;
            }

            // Incremental synchronization
            const auto& changes = events.get_queue<ComponentEvent<T>>().get_events();

            std::unordered_set<Entity, EntityHash> dirty;

            for (const auto& event : changes)
                dirty.insert(event.entity);

            for (Entity entity : dirty)
                synchronize(entity);
        });
}

} // namespace omega

#endif // OMEGA_MATERIAL_USAGE_SYSTEM_TPP