#ifndef OMEGA_EDITOR_COMPONENT_EDITOR_HPP
#define OMEGA_EDITOR_COMPONENT_EDITOR_HPP

#include <omega/core/entity/entity.hpp>
#include <omega_editor/icons/icons.hpp>

#include <typeindex>
#include <string>
#include <functional>

namespace omega
{

class ComponentSystem;

} // namespace omega

namespace omega_editor
{

struct ComponentEditorContext;

struct ComponentEditor
{
    std::type_index type{typeid(void)};
    std::string name;
    icons::DrawIcon icon = nullptr;
    int icon_priority = 0;

    std::function<bool(omega::Entity, omega::ComponentSystem&)> has;

    std::function<void(omega::Entity, omega::ComponentSystem&, ComponentEditorContext*)> draw_callback;

    std::function<void(omega::Entity, omega::ComponentSystem&)> create;
    std::function<void(omega::Entity, omega::ComponentSystem&)> remove;

    std::function<void(omega::ComponentSystem&)> prepare;

    void draw(omega::Entity entity, omega::ComponentSystem& components) const
    {
        if (draw_callback)
            draw_callback(entity, components, nullptr);
    }

    void draw(omega::Entity entity, omega::ComponentSystem& components, ComponentEditorContext& ctx) const
    {
        if (draw_callback)
            draw_callback(entity, components, &ctx);
    }
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_COMPONENT_EDITOR_HPP
