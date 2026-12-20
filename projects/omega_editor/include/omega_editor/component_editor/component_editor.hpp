#ifndef OMEGA_EDITOR_COMPONENT_EDITOR_HPP
#define OMEGA_EDITOR_COMPONENT_EDITOR_HPP

#include <omega_ecs/entity/entity.hpp>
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

// Replay data stays in the editor module that registered the component
using ComponentPropertyReplay = std::function<bool(omega::ComponentSystem&, omega::Entity, bool)>;

struct ComponentEditor
{
    std::type_index type{typeid(void)};
    std::string name;
    icons::DrawIcon icon = nullptr;
    int icon_priority = 0;

    std::function<bool(omega::Entity, omega::ComponentSystem&)> has;

    std::function<bool(omega::Entity, omega::ComponentSystem&, ComponentEditorContext*, ComponentPropertyReplay*)>
        draw_callback;

    std::function<void(omega::Entity, omega::ComponentSystem&)> create;
    std::function<void(omega::Entity, omega::ComponentSystem&)> remove;

    std::function<void(omega::ComponentSystem&)> prepare;

    bool draw(omega::Entity entity, omega::ComponentSystem& components, ComponentPropertyReplay* replay = nullptr) const
    {
        return draw_callback && draw_callback(entity, components, nullptr, replay);
    }

    bool draw(omega::Entity entity, omega::ComponentSystem& components, ComponentEditorContext& ctx,
              ComponentPropertyReplay* replay = nullptr) const
    {
        return draw_callback && draw_callback(entity, components, &ctx, replay);
    }
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_COMPONENT_EDITOR_HPP
