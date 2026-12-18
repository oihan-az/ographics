#ifndef OMEGA_EDITOR_INSPECTOR_REGISTRY_TPP
#define OMEGA_EDITOR_INSPECTOR_REGISTRY_TPP

#include <stdexcept>
#include <utility>

namespace omega_editor
{

template <typename TSelection>
void InspectorRegistry::register_inspector(std::string id, InspectorHandler<TSelection> handler)
{
    if (!handler.render)
        throw std::invalid_argument("An inspector requires a render callback");

    InspectorEntry entry;
    entry.id = std::move(id);
    entry.priority = handler.priority;
    entry.matches = [matches = std::move(handler.matches)](const Selection& selection)
    {
        const auto* value = std::get_if<TSelection>(&selection);
        return value && (!matches || matches(*value));
    };
    entry.render = [render = std::move(handler.render)](const Selection& selection)
    {
        const auto* value = std::get_if<TSelection>(&selection);
        return value && render(*value);
    };
    entry.reset = std::move(handler.reset);

    add(std::move(entry));
}

} // namespace omega_editor

#endif // OMEGA_EDITOR_INSPECTOR_REGISTRY_TPP
