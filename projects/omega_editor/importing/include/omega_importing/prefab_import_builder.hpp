#ifndef OMEGA_IMPORTING_PREFAB_IMPORT_BUILDER_HPP
#define OMEGA_IMPORTING_PREFAB_IMPORT_BUILDER_HPP

#include <omega_serialization/component/component_serialization_registry.hpp>
#include <omega_scene/prefab/prefab_asset.hpp>

#include <unordered_map>

namespace omega::importing
{

class PrefabImportBuilder
{
  public:
    PrefabImportBuilder(const ComponentSerializationRegistry& serializers, std::string name);
    PrefabImportBuilder(const PrefabImportBuilder&) = delete;
    PrefabImportBuilder& operator=(const PrefabImportBuilder&) = delete;

    size_t add_entity(std::optional<size_t> parent = {});
    void set_parent(size_t entity, size_t parent);

    template <typename T> void add_component(size_t entity, const T& component)
    {
        m_serializers.encode_component(m_asset.hierarchy.entities.at(entity).components, component, m_context);
    }

    void set_casts_shadows(bool enabled) { m_casts_shadows = enabled; }
    bool casts_shadows() const { return m_casts_shadows; }
    PrefabAsset finish();

  private:
    const ComponentSerializationRegistry& m_serializers;
    bool m_casts_shadows = true;
    PrefabAsset m_asset;
    ComponentSerializationContext m_context;
    std::unordered_map<ErasedHandle, std::string, ErasedHandleHash> m_references;
};

} // namespace omega::importing

#endif // OMEGA_IMPORTING_PREFAB_IMPORT_BUILDER_HPP
