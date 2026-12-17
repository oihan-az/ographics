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
#include <utility>

namespace omega
{

ModelSystem::ModelSystem(EntitySystem& entities, HierarchySystem& hierarchy, ComponentSystem& components,
                         GraphicsSystem& graphics, ModelImporter& importer)
    : m_entities(entities), m_hierarchy(hierarchy), m_components(components), m_graphics(graphics), m_importer(importer)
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
    return register_model(prepare(m_importer.import(path)));
}

PreparedModel ModelSystem::prepare(ImportedModel imported)
{
    PreparedModel prepared;

    prepared.name = std::move(imported.name);

    prepared.nodes = std::move(imported.nodes);
    prepared.root_nodes = std::move(imported.root_nodes);

    prepared.materials = std::move(imported.materials);

    // Prepare texture assets
    prepared.textures.reserve(imported.textures.size());
    for (auto& texture : imported.textures)
    {
        prepared.textures.push_back(
            {.metadata = describe_texture(texture.texture), .source = m_store.store(texture.texture)});

        // Release the original CPU payload as soon as
        // the processed asset source has been created
        texture.texture = {};
    }

    // Prepare mesh assets
    prepared.meshes.reserve(imported.meshes.size());
    for (auto& mesh : imported.meshes)
    {
        PreparedMesh result;
        result.name = std::move(mesh.name);
        result.primitives.reserve(mesh.primitives.size());

        for (auto& primitive : mesh.primitives)
        {
            result.primitives.push_back({.metadata = describe_mesh(primitive.mesh),
                                         .source = m_store.store(primitive.mesh),
                                         .material = primitive.material});

            primitive.mesh = {};
        }

        prepared.meshes.push_back(std::move(result));
    }

    return prepared;
}

ModelHandle ModelSystem::register_model(PreparedModel prepared)
{
    auto& assets = m_graphics.assets();

    LoadedModel model;
    model.name = std::move(prepared.name);
    model.nodes = std::move(prepared.nodes);
    model.root_nodes = std::move(prepared.root_nodes);

    size_t count = prepared.textures.size() + 2 * prepared.materials.size();

    for (const auto& mesh : prepared.meshes)
    {
        count += mesh.primitives.size();
    }

    model.references.reserve(count);

    auto own = [&](auto handle)
    {
        if (!assets.retain(handle))
        {
            assets.destroy(handle);
            throw std::runtime_error("Failed to retain model asset");
        }

        model.references.push_back(AssetId::from(handle));

        return handle;
    };

    try
    {
        // Register textures
        std::vector<TextureHandle> textures;
        textures.reserve(prepared.textures.size());
        for (auto& texture : prepared.textures)
        {
            textures.push_back(own(assets.create(std::move(texture.metadata), std::move(texture.source))));
        }

        auto resolve_texture = [&](uint32_t index)
        {
            return index == invalid_imported_index ? TextureHandle{} : textures.at(index);
        };

        // Register materials
        std::vector<MaterialHandle<PbrOpaqueMaterial>> materials;
        materials.reserve(prepared.materials.size());
        for (const auto& source : prepared.materials)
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

        // Register meshes
        model.meshes.reserve(prepared.meshes.size());

        for (auto& mesh : prepared.meshes)
        {
            LoadedMesh loaded;

            loaded.name = std::move(mesh.name);

            loaded.primitives.reserve(mesh.primitives.size());

            for (auto& primitive : mesh.primitives)
            {
                const auto material = materials.at(primitive.material);

                const auto handle =
                    own(assets.create(std::move(primitive.metadata), std::move(primitive.source), {loaded.name}));

                loaded.primitives.push_back({handle, material});
            }

            model.meshes.push_back(std::move(loaded));
        }

        return insert_model(std::move(model));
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

ModelHandle ModelSystem::insert_model(LoadedModel&& model)
{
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

ModelHandle ModelSystem::register_model(LoadedModel model)
{
    auto& assets = m_graphics.assets();
    size_t retained = 0;
    try
    {
        for (const auto& reference : model.references)
        {
            if (!assets.retain(reference))
                throw std::invalid_argument("Model refers to an invalid asset");

            ++retained;
        }

        return insert_model(std::move(model));
    }
    catch (...)
    {
        while (retained)
            assets.release(model.references[--retained]);
        throw;
    }
}

bool ModelSystem::unload(ModelHandle model)
{
    return remove_model(model, false);
}

bool ModelSystem::rollback_import(ModelHandle model)
{
    return remove_model(model, true);
}

bool ModelSystem::remove_model(ModelHandle model, bool discard_assets)
{
    if (!is_valid(model))
        return false;

    ModelSlot& slot = m_models[model.index];

    auto& assets = m_graphics.assets();
    for (const auto id : slot.model.references)
        assets.release(id);

    if (discard_assets)
        for (auto it = slot.model.references.rbegin(); it != slot.model.references.rend(); ++it)
            assets.destroy(*it);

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

bool ModelSystem::rename(ModelHandle model, std::string name)
{
    if (!is_valid(model) || name.empty())
        return false;
    m_models[model.index].model.name = std::move(name);
    return true;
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
                // model may be unloaded before that happens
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
            if (!m_hierarchy.set_parent(node_entities[child_index], node_entities[i],
                                        HierarchyTransformMode::KeepLocal))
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
