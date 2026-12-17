#ifndef OMEGA_SCENE_HPP
#define OMEGA_SCENE_HPP

#include <omega/core/entity/entity.hpp>

#include <string>
#include <unordered_map>

namespace omega
{

// Scene membership and persistent identity are independent of ECS slot allocation
class Scene
{
  public:
    const std::string& track(Entity entity);
    bool untrack(Entity entity);

    const std::unordered_map<Entity, std::string, EntityHash>& entities() const;

  private:
    friend class SceneSerializer;

    std::unordered_map<Entity, std::string, EntityHash> m_entities;
};

} // namespace omega

#endif // OMEGA_SCENE_HPP
