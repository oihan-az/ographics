#ifndef OMEGA_EDITOR_COMPONENT_HIGHLIGHT_REGISTRY_TPP
#define OMEGA_EDITOR_COMPONENT_HIGHLIGHT_REGISTRY_TPP

#include <omega/core/component/component_system.hpp>

#include <algorithm>
#include <stdexcept>
#include <utility>

namespace omega_editor
{

template <typename T>
void ComponentHighlightRegistry::register_component(std::function<void(const T&, ComponentHighlightContext&)> draw)
{
    const std::type_index type = typeid(T);

    const auto it = std::find_if(m_highlights.begin(), m_highlights.end(),
                                 [type](const ComponentHighlight& highlight) { return highlight.type == type; });

    if (it != m_highlights.end())
    {
        throw std::logic_error("Component highlight already registered");
    }

    if (!draw)
    {
        throw std::invalid_argument("Invalid component highlight callback");
    }

    ComponentHighlight highlight{};
    highlight.type = type;
    highlight.draw = [draw = std::move(draw)](omega::Entity entity, const omega::ComponentSystem& components,
                                              ComponentHighlightContext& context)
    {
        const T* component = components.get<T>(entity);
        if (component)
        {
            draw(*component, context);
        }
    };

    m_highlights.push_back(std::move(highlight));
}

template <typename T>
void ComponentHighlightRegistry::register_derived_component(
    std::function<void(const T&, ComponentHighlightContext&)> draw)
{
    const std::type_index type = typeid(T);

    const auto it = std::find_if(m_highlights.begin(), m_highlights.end(),
                                 [type](const ComponentHighlight& highlight) { return highlight.type == type; });

    if (it != m_highlights.end())
    {
        throw std::logic_error("Component highlight already registered");
    }

    if (!draw)
    {
        throw std::invalid_argument("Invalid component highlight callback");
    }

    ComponentHighlight highlight{};

    highlight.type = type;

    highlight.draw = [draw = std::move(draw)](omega::Entity entity, const omega::ComponentSystem& components,
                                              ComponentHighlightContext& context)
    {
        for (const T* component : components.get_derived<T>(entity))
        {
            if (component)
                draw(*component, context);
        }
    };

    m_highlights.push_back(std::move(highlight));
}

} // namespace omega_editor

#endif // OMEGA_EDITOR_COMPONENT_HIGHLIGHT_REGISTRY_TPP
