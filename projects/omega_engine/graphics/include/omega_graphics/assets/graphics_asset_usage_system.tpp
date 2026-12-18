#ifndef OMEGA_GRAPHICS_ASSET_USAGE_SYSTEM_TPP
#define OMEGA_GRAPHICS_ASSET_USAGE_SYSTEM_TPP

#include <algorithm>

namespace omega
{

template <typename T, typename TVisitor> void GraphicsAssetUsageSystem::register_component(TVisitor visitor)
{
    if (m_trackers.contains(typeid(T)))
        return;

    struct State
    {
        bool initialized = false;
        std::unordered_map<Entity, std::vector<ErasedHandle>, EntityHash> tracked;
    };

    auto state = std::make_shared<State>();
    Tracker tracker;
    tracker.update = [this, state, visitor = std::move(visitor)]() mutable
    {
        const auto synchronize = [&](Entity entity)
        {
            std::vector<ErasedHandle> next;
            if (const auto* component = m_components.get<T>(entity))
                visitor(*component,
                        [&](auto handle)
                        {
                            if (!handle.is_valid())
                                return;
                            auto id = ErasedHandle::from(handle);
                            if (m_assets.inspect(id) && std::find(next.begin(), next.end(), id) == next.end())
                                next.push_back(id);
                        });
            auto it = state->tracked.find(entity);
            if (it == state->tracked.end() && next.empty())
                return;

            // Prepare the bookkeeping entry before mutating counters
            if (it == state->tracked.end())
                it = state->tracked.try_emplace(entity).first;

            auto& previous = it->second;
            std::erase_if(next,
                          [&](ErasedHandle id)
                          {
                              return std::find(previous.begin(), previous.end(), id) == previous.end() &&
                                     !m_assets.retain(id, AssetReferenceKind::Component);
                          });

            for (auto id : previous)
                if (std::find(next.begin(), next.end(), id) == next.end())
                    m_assets.release(id, AssetReferenceKind::Component);

            previous = std::move(next);
            if (previous.empty())
                state->tracked.erase(it);
        };

        if (!state->initialized)
        {
            for (auto entity : m_components.entities_with<T>())
                synchronize(entity);
            state->initialized = true;
        }
        else
        {
            std::unordered_set<Entity, EntityHash> dirty;
            for (const auto& event : m_events.get_queue<ComponentEvent<T>>().get_events())
                dirty.insert(event.entity);

            for (auto entity : dirty)
                synchronize(entity);
        }
    };

    tracker.clear = [this, state]
    {
        for (const auto& [entity, refs] : state->tracked)
        {
            for (auto id : refs)
                m_assets.release(id, AssetReferenceKind::Component);
        }

        state->tracked.clear();
        state->initialized = false;
    };

    m_trackers.emplace(typeid(T), std::move(tracker));
}

} // namespace omega

#endif // OMEGA_GRAPHICS_ASSET_USAGE_SYSTEM_TPP
