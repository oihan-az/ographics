#ifndef OMEGA_EDITOR_VIEWPORT_RENDERABLES_HPP
#define OMEGA_EDITOR_VIEWPORT_RENDERABLES_HPP

#include <omega_ecs/component/component_system.hpp>
#include <omega_ecs/entity/entity_system.hpp>
#include <omega_graphics/renderable/renderable.hpp>

#include <algorithm>

namespace omega_editor
{

template <typename TF>
void for_each_viewport_renderable(const omega::EntitySystem& entities, const omega::ComponentSystem& components,
                                  TF&& visit)
{
    for (const omega::Entity entity : entities)
    {
        const auto derived = components.get_derived<omega::Renderable>(entity);
        const auto* direct = components.get<omega::Renderable>(entity);
        if (direct && std::find(derived.begin(), derived.end(), direct) == derived.end())
            visit(entity, *direct);

        for (const auto* renderable : derived)
            visit(entity, *renderable);
    }
}

} // namespace omega_editor

#endif // OMEGA_EDITOR_VIEWPORT_RENDERABLES_HPP
