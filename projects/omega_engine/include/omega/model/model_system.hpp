#ifndef OMEGA_MODEL_SYSTEM_HPP
#define OMEGA_MODEL_SYSTEM_HPP

#include <omega/core/entity/entity.hpp>
#include <omega/assets/imported_model.hpp>
#include <omega/model/model_handle.hpp>
#include <omega/mesh/mesh_handle.hpp>
#include <omega/graphics/assets/core/asset_id.hpp>
#include <omega/graphics/assets/loading/processed_asset_store.hpp>
#include <omega/material/material_handle.hpp>
#include <omega/material/materials/pbr_opaque_material.hpp>
#include <omega/model/prepared_model.hpp>

#include <filesystem>

namespace omega
{

class EntitySystem;
class HierarchySystem;
class ComponentSystem;
class GraphicsSystem;
class ModelImporter;

struct LoadedPrimitive
{
    MeshHandle mesh;
    MaterialHandle<PbrOpaqueMaterial> material;
};

struct LoadedMesh
{
    std::string name;
    std::vector<LoadedPrimitive> primitives;
};

struct LoadedModel
{
    std::string name;
    std::vector<LoadedMesh> meshes;
    std::vector<ImportedNode> nodes;
    std::vector<uint32_t> root_nodes;
    std::vector<AssetId> references;

    size_t primitive_count() const
    {
        size_t count = 0;
        for (const auto& mesh : meshes)
            count += mesh.primitives.size();

        return count;
    }
};

class ModelSystem
{
  public:
    ModelSystem(EntitySystem& entities, HierarchySystem& hierarchy, ComponentSystem& components,
                GraphicsSystem& graphics, ModelImporter& importer);

    ~ModelSystem();

    ModelHandle load(const std::filesystem::path& path);
    PreparedModel prepare(ImportedModel imported);
    ModelHandle register_model(PreparedModel prepared);

    // Register a model restored from persistent asset references
    ModelHandle register_model(LoadedModel model);

    bool unload(ModelHandle model);
    // Only for a newly loaded model whose assets have not been published or shared
    bool rollback_import(ModelHandle model);
    bool rename(ModelHandle model, std::string name);

    bool is_valid(ModelHandle model) const;
    bool has(ModelHandle model) const;

    const LoadedModel* get(ModelHandle model) const;

    bool instantiate(ModelHandle model, Entity& root, Entity parent = {});

    template <typename TCallback> void for_each(TCallback&& callback) const
    {
        for (size_t i = 0; i < m_models.size(); ++i)
        {
            const auto& slot = m_models[i];
            if (!slot.occupied)
                continue;

            callback(ModelHandle{static_cast<uint32_t>(i), slot.generation}, slot.model);
        }
    }

  private:
    struct ModelSlot
    {
        uint32_t generation = 0;
        bool occupied = false;

        LoadedModel model;
    };

    ModelHandle insert_model(LoadedModel&& model);
    bool remove_model(ModelHandle model, bool discard_assets);

    std::vector<ModelSlot> m_models;
    std::vector<uint32_t> m_free_indices;

    ProcessedAssetStore m_store;
    ModelImporter& m_importer;

    EntitySystem& m_entities;
    HierarchySystem& m_hierarchy;
    ComponentSystem& m_components;
    GraphicsSystem& m_graphics;
};

} // namespace omega

#endif // OMEGA_MODEL_SYSTEM_HPP
