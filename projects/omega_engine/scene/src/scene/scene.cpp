#include <omega_scene/scene/scene.hpp>
#include <omega/core/uuid.hpp>

#include <stdexcept>

namespace omega
{

const std::string& Scene::track(Entity entity)
{
    if (!entity.is_valid())
        throw std::invalid_argument("Cannot track an invalid entity");

    if (const auto found = m_entities.find(entity); found != m_entities.end())
        return found->second;

    return m_entities.emplace(entity, generate_uuid()).first->second;
}

bool Scene::untrack(Entity entity)
{
    return m_entities.erase(entity) != 0;
}

const std::unordered_map<Entity, std::string, EntityHash>& Scene::entities() const
{
    return m_entities;
}

} // namespace omega
