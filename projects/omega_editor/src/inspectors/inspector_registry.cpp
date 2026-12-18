#include <omega_editor/inspectors/inspector_registry.hpp>

#include <algorithm>
#include <stdexcept>
#include <utility>

namespace omega_editor
{

void InspectorRegistry::add(InspectorEntry entry)
{
    if (entry.id.empty())
        throw std::invalid_argument("An inspector requires an identifier");

    if (std::any_of(m_entries.begin(), m_entries.end(),
                    [&](const InspectorEntry& existing) { return existing.id == entry.id; }))
        throw std::invalid_argument("Duplicate inspector identifier");

    m_entries.push_back(std::move(entry));
}

const InspectorEntry* InspectorRegistry::resolve(const Selection& selection) const
{
    if (std::holds_alternative<std::monostate>(selection))
        return nullptr;

    const InspectorEntry* resolved = nullptr;

    for (const auto& entry : m_entries)
        if ((!resolved || entry.priority > resolved->priority) && entry.matches(selection))
            resolved = &entry;

    return resolved;
}

InspectorDispatcher::InspectorDispatcher(const InspectorRegistry& registry) : m_registry(registry) {}

bool InspectorDispatcher::render(Selection selection)
{
    // Keep an independent snapshot because inspection can change editor selection
    const auto* next = m_registry.resolve(selection);

    if (m_active != next || m_last_selection != selection)
    {
        if (m_active && m_active->reset)
            m_active->reset();

        if (next && next != m_active && next->reset)
            next->reset();

        m_active = next;
        m_last_selection = selection;
    }

    return m_active && m_active->render(selection);
}

} // namespace omega_editor
