#ifndef OMEGA_EDITOR_COMPONENT_HIGHLIGHT_HPP
#define OMEGA_EDITOR_COMPONENT_HIGHLIGHT_HPP

#include <omega/core/entity/entity.hpp>

#include <functional>
#include <typeindex>

namespace omega
{

class ComponentSystem;

} // namespace omega

namespace omega_editor
{

struct ComponentHighlightContext;

struct ComponentHighlight
{
    std::type_index type{typeid(void)};

    std::function<void(omega::Entity, const omega::ComponentSystem&, ComponentHighlightContext&)> draw;
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_COMPONENT_HIGHLIGHT_HPP
