#include <omega/core/component/component_system.hpp>
#include <omega/core/component/component_event.hpp>
#include <omega/core/entity/entity_event.hpp>

namespace omega
{

ComponentSystem::ComponentSystem(EventSystem& events, EntitySystem& entities) : m_events(events), m_entities(entities)
{
}

void ComponentSystem::update()
{
    // Process entity destruction first
    const auto& removed_queue = m_events.get_queue<EntityRemovedEvent>().get_events();
    if (!removed_queue.empty())
    {
        for (const EntityRemovedEvent& event : removed_queue)
        {
            for (auto& [_, storage] : m_storages)
            {
                storage->remove_destroyed(event.entity);
            }
        }
    }

    // Commit pending component structural changes
    const auto& requests = m_events.get_queue<ComponentStructuralRequestEvent>().get_events();
    for (const auto& request : requests)
    {
        const auto it = m_storages.find(request.component_type);
        if (it == m_storages.end())
            continue;

        it->second->commit_pending(request.entity, request.request_id, m_entities.is_alive(request.entity));
    }
}

std::unordered_map<std::type_index, std::unique_ptr<IComponentStorage>>& ComponentSystem::storages()
{
    return m_storages;
}

const std::unordered_map<std::type_index, std::unique_ptr<IComponentStorage>>& ComponentSystem::storages() const
{
    return m_storages;
}

const ComponentDependencyGraph& ComponentSystem::dependency_graph() const
{
    return m_dependency_graph;
}

} // namespace omega
