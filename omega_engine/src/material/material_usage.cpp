#include <omega/material/material_usage.hpp>

#include <vector>

namespace omega
{

void MaterialUsage::rebuild_active_materials(const MaterialSystem& materials)
{
    std::vector<const IMaterialUsageStorage*> storages;
    storages.reserve(m_storages.size());

    for (auto& [type, storage] : m_storages)
    {
        storage->clear_active();

        storages.push_back(storage.get());
    }

    for (const IMaterialUsageStorage* storage : storages)
        storage->visit_roots(*this, materials);
}

void MaterialUsage::update(const MaterialSystem& materials)
{
    const uint64_t material_revision = materials.revision();

    if (m_last_root_revision == m_root_revision && m_last_material_revision == material_revision)
    {
        return;
    }

    rebuild_active_materials(materials);

    m_last_root_revision = m_root_revision;
    m_last_material_revision = material_revision;

    ++m_active_revision;
}

} // namespace omega