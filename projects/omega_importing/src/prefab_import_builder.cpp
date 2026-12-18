#include <omega_importing/prefab_import_builder.hpp>

#include <omega/core/uuid.hpp>
#include <omega_serialization/entity_hierarchy/entity_hierarchy_serializer.hpp>

namespace omega::importing
{

PrefabImportBuilder::PrefabImportBuilder(const ComponentSerializationRegistry& serializers, std::string name)
    : m_serializers(serializers)
{
    m_asset.name = std::move(name);
    m_context.write_asset = [this](ErasedHandle asset)
    {
        if (const auto it = m_references.find(asset); it != m_references.end())
            return it->second;

        auto id = generate_uuid();
        m_asset.references.emplace(id, asset);
        m_references.emplace(asset, id);
        return id;
    };
}

size_t PrefabImportBuilder::add_entity(std::optional<size_t> parent)
{
    const auto index = m_asset.hierarchy.entities.size();
    std::optional<std::string> parent_id;
    if (parent)
        parent_id = m_asset.hierarchy.entities.at(*parent).id;
    m_asset.hierarchy.entities.push_back({generate_uuid(), std::move(parent_id), {}});
    return index;
}

void PrefabImportBuilder::set_parent(size_t entity, size_t parent)
{
    auto& child = m_asset.hierarchy.entities.at(entity);
    if (child.parent)
        throw std::invalid_argument("Imported node has multiple parents");
    child.parent = m_asset.hierarchy.entities.at(parent).id;
}

PrefabAsset PrefabImportBuilder::finish()
{
    EntityHierarchySerializer::validate(m_asset.hierarchy);
    return std::move(m_asset);
}

} // namespace omega::importing
