#ifndef OMEGA_EDITOR_INSPECTOR_REGISTRY_HPP
#define OMEGA_EDITOR_INSPECTOR_REGISTRY_HPP

#include <omega_editor/selection/selection.hpp>

#include <deque>
#include <functional>
#include <string>

namespace omega_editor
{

template <typename TSelection> struct InspectorHandler
{
    int priority = 0;
    std::function<bool(const TSelection&)> matches;
    std::function<bool(const TSelection&)> render;
    std::function<void()> reset;
};

struct InspectorEntry : InspectorHandler<Selection>
{
    std::string id;
};

class InspectorRegistry
{
  public:
    template <typename TSelection> void register_inspector(std::string id, InspectorHandler<TSelection> handler);

    // Highest priority wins, with registration order breaking ties
    const InspectorEntry* resolve(const Selection& selection) const;

  private:
    void add(InspectorEntry entry);

    // Entries stay valid while new inspectors are registered
    std::deque<InspectorEntry> m_entries;
};

// Tracks the active inspector independently of the presentation layer
class InspectorDispatcher
{
  public:
    explicit InspectorDispatcher(const InspectorRegistry& registry);

    InspectorDispatcher(const InspectorDispatcher&) = delete;
    InspectorDispatcher& operator=(const InspectorDispatcher&) = delete;

    bool render(Selection selection);

  private:
    const InspectorRegistry& m_registry;
    const InspectorEntry* m_active = nullptr;
    Selection m_last_selection;
};

} // namespace omega_editor

#include <omega_editor/inspectors/inspector_registry.tpp>

#endif // OMEGA_EDITOR_INSPECTOR_REGISTRY_HPP
