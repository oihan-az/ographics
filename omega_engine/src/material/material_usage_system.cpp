#include <omega/material/material_usage_system.hpp>

namespace omega
{

MaterialUsageSystem::MaterialUsageSystem(ComponentSystem& components, EventSystem& events)
    : m_components(components), m_events(events)
{
}

void MaterialUsageSystem::update(const MaterialSystem& materials)
{
    // Synchronize direct references from renderable component events
    for (auto& tracker : m_trackers)
        tracker(*this);

    const uint64_t material_revision = materials.revision();

    // Nothing affecting material usage has changed
    if (m_last_root_revision == m_root_revision && m_last_material_revision == material_revision)
    {
        return;
    }

    rebuild_active_materials(materials);

    m_last_root_revision = m_root_revision;
    m_last_material_revision = material_revision;
}

void MaterialUsageSystem::rebuild_active_materials(const MaterialSystem& materials)
{
    std::vector<IMaterialUsageStorage*> storages;
    storages.reserve(m_storages.size());

    for (auto& [type, storage] : m_storages)
    {
        storage->clear_active();
        storages.push_back(storage.get());
    }

    // Traversing dependencies may create new typed storages
    // Iterate over the snapshot to avoid invalidating map iterators
    for (IMaterialUsageStorage* storage : storages)
        storage->visit_roots(*this, materials);

    ++m_active_revision;
}

} // namespace omega