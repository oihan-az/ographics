#include <omega/model/model_system.hpp>

#include <omega/core/entity/entity_system.hpp>
#include <omega/core/name/entity_name.hpp>
#include <omega/core/hierarchy/hierarchy_system.hpp>
#include <omega/core/component/component_system.hpp>
#include <omega/graphics/graphics_system.hpp>
#include <omega/mesh/mesh_system.hpp>
#include <omega/texture/texture_system.hpp>
#include <omega/material/material_system.hpp>
#include <omega/material/material_handle.hpp>
#include <omega/material/materials/pbr_opaque_material.hpp>
#include <omega/renderable/pbr_opaque_renderable.hpp>
#include <omega/transform/transform.hpp>
#include <omega/shadows/shadow_caster.hpp>
#include <omega/assets/model_importer.hpp>

#include <vector>
#include <iostream>

namespace omega
{

ModelSystem::ModelSystem(EntitySystem& entities, HierarchySystem& hierarchy, ComponentSystem& components, GraphicsSystem& graphics, 
                         ModelImporter& importer)
    : m_entities(entities), m_hierarchy(hierarchy), m_components(components), m_graphics(graphics),
      m_importer(importer)
{
}

ModelHandle ModelSystem::load(const std::filesystem::path& path)
{
    omega::ImportedModel model = m_importer.import(path);

    uint32_t index = 0;
    if (!m_free_indices.empty())
    {
        index = m_free_indices.back();
        m_free_indices.pop_back();
    }
    else
    {
        index = static_cast<uint32_t>(m_models.size());
        m_models.emplace_back();
    }

    ModelSlot& slot = m_models[index];

    slot.model = std::move(model);
    slot.occupied = true;

    return ModelHandle{index, slot.generation};
}

bool ModelSystem::unload(ModelHandle model)
{
    if (!is_valid(model))
        return false;

    ModelSlot& slot = m_models[model.index];

    slot.model = ImportedModel{};
    slot.occupied = false;
    ++slot.generation;

    m_free_indices.push_back(model.index);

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

const ImportedModel* ModelSystem::get(ModelHandle model) const
{
    if (!is_valid(model))
        return nullptr;

    return &m_models[model.index].model;
}

bool ModelSystem::instantiate(ModelHandle model, Entity& root)
{
    const ImportedModel* imported_model = get(model);
    if (!imported_model)
        return false;

    root = Entity{};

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

    // Create each imported mesh only once
    std::vector<std::vector<MeshHandle>> mesh_handles(imported_model->meshes.size());
    std::vector<MeshHandle> created_meshes;
    for (uint32_t i = 0; i < imported_model->meshes.size(); ++i)
    {
        const ImportedMesh& imported_mesh = imported_model->meshes[i];
        mesh_handles[i].reserve(imported_mesh.primitives.size());

        for (const ImportedPrimitive& primitive : imported_mesh.primitives)
        {
            MeshHandle handle{};

            if (!m_graphics.meshes().create_mesh(primitive.mesh, handle))
            {
                for (MeshHandle created : created_meshes)
                    m_graphics.meshes().release_mesh(created);

                return false;
            }

            mesh_handles[i].push_back(handle);
            created_meshes.push_back(handle);
        }
    }


    // Create each imported texture only once
    std::vector<TextureHandle> texture_handles;
    texture_handles.reserve(imported_model->textures.size());
    for (const ImportedTexture& imported_texture : imported_model->textures)
    {
        TextureHandle handle{};
        if (!m_graphics.textures().create_texture(imported_texture.texture, handle))
        {
            for (TextureHandle created : texture_handles)
                m_graphics.textures().release_texture(created);

            return false;
        }

        texture_handles.push_back(handle);
    }

    auto resolve_texture = [&](uint32_t index) -> TextureHandle
    {
        if (index == invalid_imported_index)
            return TextureHandle{};

        return texture_handles[index];
    };

    // Create each imported material only once
    std::vector<MaterialHandle<PbrOpaqueMaterial>> material_handles;
    material_handles.reserve(imported_model->materials.size());
    for (const ImportedPbrOpaqueMaterial& imported : imported_model->materials)
    {
        OpaqueMaterial opaque{};
        opaque.base_color_factor = imported.base_color_factor;
        opaque.base_color_texture = resolve_texture(imported.base_color_texture);
        opaque.alpha_mask = imported.alpha_mask;
        opaque.alpha_cutoff = imported.alpha_cutoff;

        PbrOpaqueMaterial material{};
        material.opaque_material = m_graphics.materials().create(opaque);

        material.metallic_factor = imported.metallic_factor;
        material.roughness_factor = imported.roughness_factor;
        material.emissive_factor = imported.emissive_factor;
        material.normal_scale = imported.normal_scale;
        material.occlusion_strength = imported.occlusion_strength;

        material.metallic_roughness_texture = resolve_texture(imported.metallic_roughness_texture);
        material.normal_texture = resolve_texture(imported.normal_texture);
        material.occlusion_texture = resolve_texture(imported.occlusion_texture);
        material.emissive_texture = resolve_texture(imported.emissive_texture);

        material_handles.push_back(m_graphics.materials().create(material));
    }

    std::vector<Entity> node_entities(imported_model->nodes.size());
    std::vector<Entity> created_entities;

    auto rollback = [&]()
    {
        for (auto it = created_entities.rbegin(); it != created_entities.rend(); ++it)
        {
            m_entities.destroy_entity(*it);
        }

        for (MeshHandle handle : created_meshes)
            m_graphics.meshes().release_mesh(handle);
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
            const auto& handles = mesh_handles[mesh_index];

            for (uint32_t primitive_index = 0; primitive_index < imported_mesh.primitives.size(); ++primitive_index)
            {
                const ImportedPrimitive& primitive = imported_mesh.primitives[primitive_index];
                const MeshHandle mesh_handle = handles[primitive_index];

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
                renderable.mesh = mesh_handle;
                renderable.material = material_handles[primitive.material];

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

    root = node_entities[root_index];

    // Identify the model instance by its imported model name
    if (!imported_model->name.empty())
        set_entity_name(root, m_components, imported_model->name);

    return true;
}

} // namespace omega