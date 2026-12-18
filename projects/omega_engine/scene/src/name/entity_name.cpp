#include <omega_scene/name/entity_name.hpp>
#include <omega_ecs/component/component_system.hpp>

#include <utility>

namespace omega
{

const Name* get_entity_name(Entity entity, const omega::ComponentSystem& components)
{
    // Respect pending component removals
    if (!components.has_requested<Name>(entity))
        return nullptr;

    // Prefer pending additions or replacements
    if (const auto* pending = components.get_pending<Name>(entity))
        return pending;

    return components.get<Name>(entity);
}

std::string default_entity_name(Entity entity)
{
    return "Entity " + std::to_string(entity.index);
}

std::string entity_display_name(Entity entity, const omega::ComponentSystem& components)
{
    if (const auto* name = get_entity_name(entity, components))
    {
        if (!name->value.empty())
            return name->value;
    }

    return default_entity_name(entity);
}

bool set_entity_name(Entity entity, ComponentSystem& components, const std::string& value)
{
    // An empty name restores the default entity label
    if (value.empty())
        return components.remove<Name>(entity);

    if (components.has_requested<Name>(entity))
    {
        // Modify a pending addition or replacement
        if (auto* pending = components.get_pending<Name>(entity))
        {
            if (pending->value == value)
                return false;

            pending->value = std::move(value);

            return true;
        }

        // Modify a committed component
        if (auto* name = components.get<Name>(entity))
        {
            if (name->value == value)
                return false;

            name->value = std::move(value);

            components.mark_dirty<Name>(entity);

            return true;
        }
    }

    // Create the component if the entity is unnamed
    return components.add(entity, Name{std::move(value)});
}

} // namespace omega
