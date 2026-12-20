#ifndef OMEGA_ENTITY_HIERARCHY_SERIALIZER_HPP
#define OMEGA_ENTITY_HIERARCHY_SERIALIZER_HPP

#include <omega_serialization/entity_hierarchy/entity_hierarchy_desc.hpp>
#include <omega_serialization/component/component_serialization_context.hpp>
#include <omega_ecs/entity/entity.hpp>

#include <functional>
#include <typeindex>
#include <unordered_map>

namespace omega
{

class ComponentSerializationRegistry;
class ComponentSystem;
class EntitySystem;
class HierarchySystem;

using EntityHierarchyEntities = std::unordered_map<Entity, std::string, EntityHash>;

struct EntityHierarchyInstance
{
    EntityHierarchyEntities entities;
    std::vector<Entity> roots;
};

class EntityHierarchySerializer
{
  public:
    static void validate(const EntityHierarchyDesc& desc);
    static nlohmann::json serialize(const EntityHierarchyDesc& desc);
    static EntityHierarchyDesc deserialize(const nlohmann::json& data);

    using ComponentFilter = std::function<bool(Entity, std::type_index)>;

    static EntityHierarchyDesc capture(const EntityHierarchyEntities& members, const EntitySystem& entities,
                                       const ComponentSystem& components, const HierarchySystem& hierarchy,
                                       const ComponentSerializationRegistry& registry,
                                       const ComponentSerializationContext& context = {},
                                       bool allow_external_parent = false,
                                       const ComponentFilter& include_component = {});

    // Apply a validated hierarchy description to committed entities matched by persistent ID
    static EntityHierarchyEntities reconcile(const EntityHierarchyDesc& current, const EntityHierarchyDesc& desired,
                                             const EntityHierarchyEntities& members, EntitySystem& entities,
                                             ComponentSystem& components, HierarchySystem& hierarchy,
                                             const ComponentSerializationRegistry& registry,
                                             const ComponentSerializationContext& context = {});

    static EntityHierarchyInstance instantiate(const EntityHierarchyDesc& desc, EntitySystem& entities,
                                               ComponentSystem& components, HierarchySystem& hierarchy,
                                               const ComponentSerializationRegistry& registry,
                                               const ComponentSerializationContext& context = {}, Entity parent = {});
};

} // namespace omega

#endif // OMEGA_ENTITY_HIERARCHY_SERIALIZER_HPP
