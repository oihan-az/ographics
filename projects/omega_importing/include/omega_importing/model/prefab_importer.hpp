#ifndef OMEGA_IMPORTING_PREFAB_IMPORTER_HPP
#define OMEGA_IMPORTING_PREFAB_IMPORTER_HPP

#include <omega_importing/model/prepared_model.hpp>
#include <omega_importing/model/model_material_import_registry.hpp>
#include <omega_importing/model/model_primitive_registry.hpp>
#include <omega_scene/prefab/prefab_handle.hpp>

namespace omega
{
class PrefabSystem;
} // namespace omega

namespace omega::importing
{

class PrefabImporter
{
  public:
    PrefabImporter(GraphicsAssetSystem& assets, PrefabSystem& prefabs,
                   const ComponentSerializationRegistry& serializers)
        : m_assets(assets), m_prefabs(prefabs), m_serializers(serializers)
    {
    }

    static PreparedModel prepare(ImportedModel imported);
    PrefabHandle finalize(AssetImportContext& transaction, PreparedModel prepared) const;

    ModelMaterialImportRegistry& materials() { return m_materials; }
    ModelPrimitiveRegistry& primitives() { return m_primitives; }

  private:
    GraphicsAssetSystem& m_assets;
    PrefabSystem& m_prefabs;
    const ComponentSerializationRegistry& m_serializers;
    ModelMaterialImportRegistry m_materials;
    ModelPrimitiveRegistry m_primitives;
};

} // namespace omega::importing

#endif // OMEGA_IMPORTING_PREFAB_IMPORTER_HPP
