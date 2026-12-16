#ifndef OMEGA_EDITOR_DEBUG_VISUALIZATION_REGISTRY_HPP
#define OMEGA_EDITOR_DEBUG_VISUALIZATION_REGISTRY_HPP

#include <functional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace omega_editor
{

// One registry per installed scene graph; callbacks borrow graph-owned features
class DebugVisualizationRegistry
{
  public:
    struct Entry
    {
        std::string id;
        std::string name;
        std::string category;
        std::function<void(bool)> set_enabled;
        std::function<void()> draw_settings;
    };

    void register_visualization(Entry entry)
    {
        if (entry.id.empty() || !entry.set_enabled || find(entry.id))
            throw std::invalid_argument("Invalid or duplicate debug visualization");
        entry.set_enabled(false);
        m_entries.push_back(std::move(entry));
    }

    const std::vector<Entry>& entries() const { return m_entries; }
    std::string_view active_id() const { return m_active_id; }
    const Entry* active() const { return find(m_active_id); }

    void select(std::string_view id)
    {
        if (id == m_active_id)
            return;
        if (!id.empty() && !find(id))
            throw std::invalid_argument("Unknown debug visualization");
        std::string next(id);
        for (const auto& entry : m_entries)
            entry.set_enabled(entry.id == next);
        m_active_id = std::move(next);
    }

  private:
    const Entry* find(std::string_view id) const
    {
        for (const auto& entry : m_entries)
            if (entry.id == id)
                return &entry;
        return nullptr;
    }

    std::vector<Entry> m_entries;
    std::string m_active_id;
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_DEBUG_VISUALIZATION_REGISTRY_HPP
