#ifndef OMEGA_EDITOR_COMPONENT_HIGHLIGHT_REGISTRY_HPP
#define OMEGA_EDITOR_COMPONENT_HIGHLIGHT_REGISTRY_HPP

#include <omega_editor/component_highlight/component_highlight.hpp>

#include <functional>
#include <vector>

namespace omega_editor
{

struct SelectionHighlightSettings;

class ComponentHighlightRegistry
{
  public:
    template <typename T> void register_component(std::function<void(const T&, ComponentHighlightContext&)> draw);
    template <typename T>
    void register_derived_component(std::function<void(const T&, ComponentHighlightContext&)> draw);

    void draw(omega::Entity entity, const omega::ComponentSystem& components, ComponentHighlightContext& context,
              const SelectionHighlightSettings& settings) const;

    const std::vector<ComponentHighlight>& highlights() const;

  private:
    std::vector<ComponentHighlight> m_highlights;
};

} // namespace omega_editor

#include "component_highlight_registry.tpp"

#endif // OMEGA_EDITOR_COMPONENT_HIGHLIGHT_REGISTRY_HPP
