#include <omega/material/material_usage_system.hpp>

namespace omega
{

MaterialUsageSystem::MaterialUsageSystem(ComponentSystem& components, EventSystem& events)
    : m_components(components), m_events(events)
{
}

void MaterialUsageSystem::update(const MaterialSystem& materials)
{
    for (auto& tracker : m_trackers)
        tracker(*this);

    MaterialUsage::update(materials);
}

} // namespace omega