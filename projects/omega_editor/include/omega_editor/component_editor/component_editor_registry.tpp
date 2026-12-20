#ifndef OMEGA_EDITOR_COMPONENT_EDITOR_REGISTRY_TPP
#define OMEGA_EDITOR_COMPONENT_EDITOR_REGISTRY_TPP

#include <omega_ecs/component/component_system.hpp>

#include <algorithm>
#include <optional>
#include <type_traits>
#include <stdexcept>
#include <utility>

namespace omega_editor
{

template <typename T>
void ComponentEditorRegistry::register_component(std::string name, std::function<bool(T&)> draw, icons::DrawIcon icon,
                                                 int icon_priority, bool copy_for_undo)
{
    register_component_impl<T>(
        std::move(name), [draw = std::move(draw)](T& component, ComponentEditorContext*)
        { return draw && draw(component); }, icon, icon_priority, copy_for_undo);
}

template <typename T>
void ComponentEditorRegistry::register_component(std::string name,
                                                 std::function<bool(T&, ComponentEditorContext&)> draw,
                                                 icons::DrawIcon icon, int icon_priority, bool copy_for_undo)
{
    register_component_impl<T>(
        std::move(name), [draw = std::move(draw)](T& component, ComponentEditorContext* ctx)
        { return ctx && draw && draw(component, *ctx); }, icon, icon_priority, copy_for_undo);
}

template <typename T>
void ComponentEditorRegistry::register_component_impl(std::string name,
                                                      std::function<bool(T&, ComponentEditorContext*)> draw,
                                                      icons::DrawIcon icon, int icon_priority, bool copy_for_undo)
{
    const std::type_index type = typeid(T);

    const auto it = std::find_if(m_editors.begin(), m_editors.end(),
                                 [type](const ComponentEditor& editor) { return editor.type == type; });

    if (it != m_editors.end())
        throw std::logic_error("Component editor already registered");

    ComponentEditor editor{};

    editor.type = type;
    editor.name = std::move(name);
    editor.icon = icon ? icon : icons::draw_default_component;
    editor.icon_priority = icon_priority;

    editor.has = [](omega::Entity entity, omega::ComponentSystem& components)
    {
        return components.has<T>(entity);
    };

    editor.draw_callback =
        [draw = std::move(draw), copy_for_undo](omega::Entity entity, omega::ComponentSystem& components,
                                                ComponentEditorContext* ctx, ComponentPropertyReplay* replay)
    {
        T* component = components.get<T>(entity);
        if (!component || !draw)
            return false;

        std::optional<T> before;
        if constexpr (std::is_copy_constructible_v<T> && std::is_copy_assignable_v<T>)
        {
            if (copy_for_undo && replay)
                before.emplace(*component);
        }

        if (!draw(*component, ctx))
            return false;

        components.mark_dirty<T>(entity);
        if constexpr (std::is_copy_constructible_v<T> && std::is_copy_assignable_v<T>)
        {
            if (before)
            {
                *replay = [before = *before, after = *component](omega::ComponentSystem& system, omega::Entity target,
                                                                 bool forward)
                {
                    auto* value = system.get<T>(target);
                    if (!value || !system.has_requested<T>(target))
                        return false;
                    *value = forward ? after : before;
                    return system.mark_dirty<T>(target);
                };
            }
        }

        return true;
    };

    editor.create = [](omega::Entity entity, omega::ComponentSystem& components)
    {
        components.add<T>(entity, T{});
    };

    editor.remove = [](omega::Entity entity, omega::ComponentSystem& components)
    {
        components.remove<T>(entity);
    };

    editor.prepare = [](omega::ComponentSystem& components)
    {
        components.get_storage<T>();
    };

    m_editors.push_back(std::move(editor));
}

} // namespace omega_editor

#endif // OMEGA_EDITOR_COMPONENT_EDITOR_REGISTRY_TPP
