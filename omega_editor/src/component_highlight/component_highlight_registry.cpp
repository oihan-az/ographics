#include <omega_editor/component_highlight/component_highlight_registry.hpp>
#include <omega_editor/rendering/selection_highlight_settings.hpp>

namespace omega_editor
{

void ComponentHighlightRegistry::draw(omega::Entity entity, const omega::ComponentSystem& components,
                                      ComponentHighlightContext& context,
                                      const SelectionHighlightSettings& settings) const
{
    if (!settings.enabled)
        return;

    for (const ComponentHighlight& highlight : m_highlights)
    {
        if (highlight.draw)
        {
            highlight.draw(entity, components, context);
        }
    }
}

const std::vector<ComponentHighlight>& ComponentHighlightRegistry::highlights() const
{
    return m_highlights;
}

} // namespace omega_editor
