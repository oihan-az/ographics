#include <omega/model/model_system.hpp>

#include <omega/core/entity/entity_system.hpp>
#include <omega/core/name/entity_name.hpp>
#include <omega/core/hierarchy/hierarchy_system.hpp>
#include <omega/core/component/component_system.hpp>
#include <omega/graphics/graphics_system.hpp>
#include <omega/graphics/assets/graphics_asset_system.hpp>
#include <omega/material/material_handle.hpp>
#include <omega/material/materials/pbr_opaque_material.hpp>
#include <omega/renderable/pbr_opaque_renderable.hpp>
#include <omega/transform/transform.hpp>
#include <omega/shadows/shadow_caster.hpp>
#include <omega/assets/model_importer.hpp>

#include <vector>
#include <stdexcept>
#include <limits>

namespace omega
{

ModelSystem::ModelSystem(EntitySystem& entities, HierarchySystem& hierarchy, ComponentSystem& components, GraphicsSystem& graphics, 
                         ModelImporter& importer)
    : m_entities(entities), m_hierarchy(hierarchy), m_components(components), m_graphics(graphics),
      m_importer(importer)
{
}

ModelSystem::~ModelSystem()
{
    for (auto& slot : m_models)
        if (slot.occupied)
            for (auto id : slot.model.references)
                m_graphics.assets().release(id);
}

ModelHandle ModelSystem::load(const std::filesystem::path& path)
{
    auto imported = m_importer.import(path);
    auto& assets = m_graphics.assets();
    LoadedModel model;
    model.name = std::move(imported.name);
    model.nodes = std::move(imported.nodes);
    model.root_nodes = std::move(imported.root_nodes);

    size_t count = imported.textures.size() + 2 * imported.materials.size();
    for (const auto& mesh : imported.meshes) count += mesh.primitives.size();
    model.references.reserve(count);
    auto own = [&](auto handle)
    {
        if (!assets.retain(handle)) throw std::runtime_error("Failed to retain model asset");
        model.references.push_back(AssetId::from(handle));
        return handle;
    };
    try
    {
        std::vector<TextureHandle> textures;
        textures.reserve(imported.textures.size());
        for (auto& texture : imported.textures)
        {
            textures.push_back(own(assets.create(describe_texture(texture.texture),
                                                 m_store.store(texture.texture))));
            texture.texture = {};
        }
        auto resolve_texture = [&](uint32_t index)
        {
            return index == invalid_imported_index ? TextureHandle{} : textures.at(index);
        };
        std::vector<MaterialHandle<PbrOpaqueMaterial>> materials;
        materials.reserve(imported.materials.size());
        for (const auto& source : imported.materials)
        {
            OpaqueMaterial opaque{};
            opaque.base_color_factor = source.base_color_factor;
            opaque.base_color_texture = resolve_texture(source.base_color_texture);
            opaque.alpha_mask = source.alpha_mask;
            opaque.alpha_cutoff = source.alpha_cutoff;
            PbrOpaqueMaterial material{};
            material.opaque_material = own(assets.create(opaque));
            material.metallic_factor = source.metallic_factor;
            material.roughness_factor = source.roughness_factor;
            material.emissive_factor = source.emissive_factor;
            material.normal_scale = source.normal_scale;
            material.occlusion_strength = source.occlusion_strength;
            material.metallic_roughness_texture = resolve_texture(source.metallic_roughness_texture);
            material.normal_texture = resolve_texture(source.normal_texture);
            material.occlusion_texture = resolve_texture(source.occlusion_texture);
            material.emissive_texture = resolve_texture(source.emissive_texture);
            materials.push_back(own(assets.create(material)));
        }
        model.meshes.reserve(imported.meshes.size());
        for (auto& mesh : imported.meshes)
        {
            LoadedMesh loaded;
            loaded.name = std::move(mesh.name);
            loaded.primitives.reserve(mesh.primitives.size());
            for (auto& primitive : mesh.primitives)
            {
                auto material = materials.at(primitive.material);
                auto handle = own(assets.create(describe_mesh(primitive.mesh),
                                                m_store.store(primitive.mesh), {loaded.name}));
                loaded.primitives.push_back({handle, material});
                primitive.mesh = {};
            }
            model.meshes.push_back(std::move(loaded));
        }
        uint32_t index;
        if (!m_free_indices.empty())
        {
            index = m_free_indices.back();
            m_free_indices.pop_back();
        }
        else
        {
            if (m_models.size() >= std::numeric_limits<uint32_t>::max())
                throw std::overflow_error("Model registry exhausted");
            index = static_cast<uint32_t>(m_models.size());
            m_models.emplace_back();
        }
        auto& slot = m_models[index];
        slot.model = std::move(model);
        slot.occupied = true;
        return {index, slot.generation};
    }
    catch (...)
    {
        for (auto it = model.references.rbegin(); it != model.references.rend(); ++it)
        {
            assets.release(*it);
            assets.destroy(*it);
        }
        throw;
    }
}

bool ModelSystem::unload(ModelHandle model)
{
    if (!is_valid(model))
        return false;

    ModelSlot& slot = m_models[model.index];

    for (auto id : slot.model.references)
        m_graphics.assets().release(id);
    slot.model = LoadedModel{};
    slot.occupied = false;
    if (slot.generation != std::numeric_limits<uint32_t>::max())
    {
        ++slot.generation;
        m_free_indices.push_back(model.index);
    }

    return true;
}

bool ModelSystem::is_valid(ModelHandle model) const
{
    return model.is_valid() && model.index < m_models.size() && m_models[model.index].occupied &&
           m_models[model.index].generation == model.generation;
}

bool ModelSystem::has(ModelHandle model) const
{
    return is_valid(model);
}

const LoadedModel* ModelSystem::get(ModelHandle model) const
{
    if (!is_valid(model))
        return nullptr;

    return &m_models[model.index].model;
}

bool ModelSystem::instantiate(ModelHandle model, Entity& root, Entity parent)
{
    root = Entity{};

    const LoadedModel* imported_model = get(model);
    if (!imported_model)
        return false;

    if (parent.is_valid() && !m_entities.is_alive(parent))
    {
        return false;
    }

    if (imported_model->nodes.empty() || imported_model->root_nodes.empty())
        return false;

    // Validate node references before creating anything
    for (const ImportedNode& node : imported_model->nodes)
    {
        for (uint32_t mesh_index : node.meshes)
        {
            if (mesh_index >= imported_model->meshes.size())
                return false;
        }

        for (uint32_t child_index : node.children)
        {
            if (child_index >= imported_model->nodes.size())
                return false;
        }
    }

    std::vector<Entity> node_entities(imported_model->nodes.size());
    std::vector<Entity> created_entities;

    auto rollback = [&]()
    {
        for (auto it = created_entities.rbegin(); it != created_entities.rend(); ++it)
        {
            m_entities.destroy_entity(*it);
        }

    };

    // Create node entities and their transforms
    for (uint32_t i = 0; i < imported_model->nodes.size(); ++i)
    {
        const ImportedNode& node = imported_model->nodes[i];

        const Entity entity = m_entities.create_entity();

        if (!entity.is_valid())
        {
            rollback();
            return false;
        }

        node_entities[i] = entity;
        created_entities.push_back(entity);

        // Preserve the imported node name
        if (!node.name.empty())
            set_entity_name(entity, m_components, node.name);

        if (!m_components.add<Transform>(entity, imported_model->nodes[i].local_transform))
        {
            rollback();
            return false;
        }
    }

    // Create a renderable child entity for every primitive
    for (uint32_t i = 0; i < imported_model->nodes.size(); ++i)
    {
        const ImportedNode& node = imported_model->nodes[i];
        const Entity parent = node_entities[i];

        for (uint32_t mesh_index : node.meshes)
        {
            const auto& imported_mesh = imported_model->meshes[mesh_index];

            for (uint32_t primitive_index = 0; primitive_index < imported_mesh.primitives.size(); ++primitive_index)
            {
                const LoadedPrimitive& primitive = imported_mesh.primitives[primitive_index];

                const Entity renderable_entity = m_entities.create_entity();

                if (!renderable_entity.is_valid())
                {
                    rollback();
                    return false;
                }

                created_entities.push_back(renderable_entity);

                // Preserve the imported mesh name
                std::string name = imported_mesh.name;
                if (name.empty())
                    name = "Mesh " + std::to_string(mesh_index);

                // Distinguish primitives belonging to the same mesh
                if (imported_mesh.primitives.size() > 1)
                    name += " / Primitive " + std::to_string(primitive_index);

                set_entity_name(renderable_entity, m_components, std::move(name));

                if (!m_components.add<Transform>(renderable_entity, Transform{}))
                {
                    rollback();
                    return false;
                }

                PbrOpaqueRenderable renderable{};
                renderable.mesh = primitive.mesh;
                renderable.material = primitive.material;

                // Components are committed on the next ECS update. The
                // model may be unloaded before that happens.
                auto& usage = m_graphics.asset_usage();
                usage.hold_until_update(AssetId::from(renderable.mesh));
                usage.hold_until_update(AssetId::from(renderable.material));

                if (!m_components.add<PbrOpaqueRenderable>(renderable_entity, renderable))
                {
                    rollback();
                    return false;
                }

                if (!m_components.add<ShadowCaster>(renderable_entity, ShadowCaster{}))
                {
                    rollback();
                    return false;
                }

                if (!m_hierarchy.set_parent(renderable_entity, parent, HierarchyTransformMode::KeepLocal))
                {
                    rollback();
                    return false;
                }
            }
        }
    }

    // Reconstruct the imported node hierarchy
    for (uint32_t i = 0; i < imported_model->nodes.size(); ++i)
    {
        for (uint32_t child_index : imported_model->nodes[i].children)
        {
            if (!m_hierarchy.set_parent(node_entities[child_index], node_entities[i], HierarchyTransformMode::KeepLocal))
            {
                rollback();
                return false;
            }
        }
    }

    // Resolve the root entity
    if (imported_model->root_nodes.size() != 1)
    {
        rollback();
        return false;
    }

    const uint32_t root_index = imported_model->root_nodes.front();
    if (root_index >= node_entities.size())
    {
        rollback();
        return false;
    }

    const Entity instance_root = node_entities[root_index];

    if (!imported_model->name.empty())
    {
        set_entity_name(instance_root, m_components, imported_model->name);
    }

    if (parent.is_valid())
    {
        if (!m_hierarchy.set_parent(instance_root, parent, HierarchyTransformMode::KeepLocal))
        {
            rollback();
            return false;
        }
    }

    root = instance_root;

    return true;
}

} // namespace omega