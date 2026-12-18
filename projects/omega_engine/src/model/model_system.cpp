#include <omega/model/model_system.hpp>

#include <omega/core/entity/entity_system.hpp>
#include <omega/core/name/entity_name.hpp>
#include <omega/core/hierarchy/hierarchy_system.hpp>
#include <omega/core/component/component_system.hpp>
#include <omega/graphics/assets/graphics_asset_system.hpp>
#include <omega/graphics/assets/graphics_asset_usage_system.hpp>
#include <omega/model/model_import_context.hpp>
#include <omega/transform/transform.hpp>
#include <omega/assets/model_importer.hpp>

#include <vector>
#include <stdexcept>
#include <limits>
#include <utility>
#include <unordered_set>

namespace omega
{

ModelSystem::ModelSystem(EntitySystem& entities, HierarchySystem& hierarchy, ComponentSystem& components,
                         GraphicsAssetSystem& assets, GraphicsAssetUsageSystem& usage, ModelImporter& importer)
    : m_importer(importer),
      m_entities(entities),
      m_hierarchy(hierarchy),
      m_components(components),
      m_assets(assets),
      m_usage(usage)
{
}

ModelSystem::~ModelSystem()
{
    for (auto& slot : m_models)
        if (slot.occupied)
            for (auto id : slot.model.references)
                m_assets.release(id);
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
    auto& assets = m_assets;

    LoadedModel model;
    model.name = std::move(prepared.name);
    model.nodes = std::move(prepared.nodes);
    model.root_nodes = std::move(prepared.root_nodes);

    size_t count = prepared.textures.size() + prepared.materials.size();

    for (const auto& mesh : prepared.meshes)
    {
        count += mesh.primitives.size();
    }

    model.references.reserve(count);

    for (const auto& source : prepared.materials)
        if (!m_material_importers.contains(source.type()))
            throw std::invalid_argument("Unsupported imported material type");

    ModelImportContext context(assets, model.references);

    try
    {
        // Register textures
        std::vector<TextureHandle> textures;
        textures.reserve(prepared.textures.size());
        for (auto& texture : prepared.textures)
        {
            textures.push_back(
                context.create([&](GraphicsAssetSystem& system)
                               { return system.create(std::move(texture.metadata), std::move(texture.source)); }));
        }

        context.m_textures = textures;

        // Convert imported material descriptions through their registered adapters
        std::vector<AssetId> materials;
        materials.reserve(prepared.materials.size());
        for (const auto& source : prepared.materials)
        {
            const auto material = m_material_importers.import(source, context);
            if (!m_primitive_handlers.contains(material.type))
                throw std::invalid_argument("No primitive handler for imported model material");

            materials.push_back(material);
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

                const auto handle = context.create(
                    [&](GraphicsAssetSystem& system)
                    {
                        return system.create(std::move(primitive.metadata), std::move(primitive.source), {loaded.name});
                    });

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
    auto& assets = m_assets;

    // Ensure every primitive asset is retained even when a caller omits it from references
    std::unordered_set<AssetId, AssetIdHash> seen;
    std::vector<AssetId> references;
    const auto append = [&](AssetId id)
    {
        if (seen.insert(id).second)
            references.push_back(id);
    };
    for (const auto& id : model.references)
        append(id);
    for (const auto& mesh : model.meshes)
        for (const auto& primitive : mesh.primitives)
        {
            if (!primitive.mesh.is_valid() || !m_primitive_handlers.contains(primitive.material.type))
                throw std::invalid_argument("Unsupported model primitive");
            append(AssetId::from(primitive.mesh));
            append(primitive.material);
        }
    model.references = std::move(references);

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

    auto& assets = m_assets;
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

    if (imported_model->nodes.empty() || imported_model->root_nodes.size() != 1 ||
        imported_model->root_nodes.front() >= imported_model->nodes.size())
        return false;

    // Validate node references and reserve rollback storage before creating anything
    size_t entity_count = imported_model->nodes.size();
    for (const ModelNode& node : imported_model->nodes)
    {
        for (uint32_t mesh_index : node.meshes)
        {
            if (mesh_index >= imported_model->meshes.size())
                return false;
            const auto count = imported_model->meshes[mesh_index].primitives.size();
            if (count > std::numeric_limits<size_t>::max() - entity_count)
                return false;
            entity_count += count;
        }

        for (uint32_t child_index : node.children)
        {
            if (child_index >= imported_model->nodes.size())
                return false;
        }
    }

    // Reject unsupported or missing primitive assets before creating entities
    for (const auto& mesh : imported_model->meshes)
        for (const auto& primitive : mesh.primitives)
            if (!m_primitive_handlers.contains(primitive.material.type) || !m_assets.inspect(primitive.mesh) ||
                !m_assets.inspect(primitive.material))
                return false;

    std::vector<Entity> node_entities(imported_model->nodes.size());
    std::vector<Entity> created_entities;
    created_entities.reserve(entity_count);

    auto rollback = [&]()
    {
        for (auto it = created_entities.rbegin(); it != created_entities.rend(); ++it)
        {
            m_entities.destroy_entity(*it);
        }
    };

    try
    {
        // Create node entities and their transforms
        for (uint32_t i = 0; i < imported_model->nodes.size(); ++i)
        {
            const ModelNode& node = imported_model->nodes[i];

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
            const ModelNode& node = imported_model->nodes[i];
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

                    // Hold primitive assets until deferred component changes are committed
                    m_usage.hold_until_update(AssetId::from(primitive.mesh));
                    m_usage.hold_until_update(primitive.material);

                    if (!m_primitive_handlers.instantiate(renderable_entity, primitive, m_components))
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
        const Entity instance_root = node_entities[imported_model->root_nodes.front()];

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
    catch (...)
    {
        rollback();
        throw;
    }
}

} // namespace omega
