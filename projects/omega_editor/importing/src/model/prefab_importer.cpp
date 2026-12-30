#include <omega_importing/model/prefab_importer.hpp>

#include <omega_scene/name/name.hpp>
#include <omega_graphics/assets/loading/processed_asset_store.hpp>
#include <omega_scene/prefab/prefab_system.hpp>

#include <stdexcept>
#include <utility>

namespace omega::importing
{

PreparedModel PrefabImporter::prepare(ImportedModel imported)
{
    ProcessedAssetStore store;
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
            {.metadata = describe_texture(texture.texture), .source = store.store(texture.texture)});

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
        result.casts_shadows = mesh.casts_shadows;
        result.primitives.reserve(mesh.primitives.size());

        for (auto& primitive : mesh.primitives)
        {
            result.primitives.push_back({.metadata = describe_mesh(primitive.mesh),
                                         .source = store.store(primitive.mesh),
                                         .material = primitive.material});

            primitive.mesh = {};
        }

        prepared.meshes.push_back(std::move(result));
    }

    return prepared;
}

PrefabHandle PrefabImporter::finalize(AssetImportContext& transaction, PreparedModel prepared) const
{
    if (prepared.nodes.empty() || prepared.root_nodes.size() != 1 ||
        prepared.root_nodes.front() >= prepared.nodes.size())
        throw std::invalid_argument("Invalid imported hierarchy");

    // Register the independent assets before composing the prefab that depends on them
    std::vector<TextureHandle> textures;
    textures.reserve(prepared.textures.size());
    for (auto& texture : prepared.textures)
        textures.push_back(transaction.create<TextureHandle>(
            [&] { return m_assets.create(std::move(texture.metadata), std::move(texture.source)); },
            [&assets = m_assets](TextureHandle handle) { assets.destroy(handle); }));

    ModelImportContext context(transaction, m_assets, textures);
    std::vector<ErasedHandle> materials;
    materials.reserve(prepared.materials.size());
    for (const auto& source : prepared.materials)
    {
        const auto material = m_materials.import(source, context);
        if (!m_primitives.contains(material.type))
            throw std::invalid_argument("No primitive handler for imported material");
        materials.push_back(material);
    }

    struct Primitive
    {
        MeshHandle mesh;
        ErasedHandle material;
    };
    std::vector<std::vector<Primitive>> meshes;
    meshes.reserve(prepared.meshes.size());
    for (auto& mesh : prepared.meshes)
    {
        auto& primitives = meshes.emplace_back();
        for (auto& primitive : mesh.primitives)
        {
            const auto material = materials.at(primitive.material);
            const auto handle = context.create(
                [&](GraphicsAssetSystem& assets)
                {
                    return assets.create(std::move(primitive.metadata), std::move(primitive.source),
                                         {.name = mesh.name});
                });
            primitives.push_back({handle, material});
        }
    }

    PrefabImportBuilder builder(m_serializers, prepared.name);
    std::vector<size_t> nodes;
    nodes.reserve(prepared.nodes.size());
    for (size_t i = 0; i < prepared.nodes.size(); ++i)
    {
        const auto& node = prepared.nodes[i];
        const auto entity = builder.add_entity();
        nodes.push_back(entity);
        const auto& name = i == prepared.root_nodes.front() && !prepared.name.empty() ? prepared.name : node.name;
        if (!name.empty())
            builder.add_component(entity, Name{name});
        builder.add_component(entity, node.local_transform);
    }

    for (size_t i = 0; i < prepared.nodes.size(); ++i)
    {
        const auto& node = prepared.nodes[i];
        for (auto child : node.children)
            builder.set_parent(nodes.at(child), nodes[i]);

        for (auto mesh_index : node.meshes)
        {
            const auto& primitives = meshes.at(mesh_index);
            for (size_t j = 0; j < primitives.size(); ++j)
            {
                const auto& primitive = primitives[j];
                const auto entity = builder.add_entity(nodes[i]);
                auto name = prepared.meshes.at(mesh_index).name;
                if (name.empty())
                    name = "Mesh " + std::to_string(mesh_index);
                if (primitives.size() > 1)
                    name += " / Primitive " + std::to_string(j);
                builder.add_component(entity, Name{std::move(name)});
                builder.add_component(entity, Transform{});
                builder.set_casts_shadows(prepared.meshes.at(mesh_index).casts_shadows);
                m_primitives.write(builder, entity, primitive.mesh, primitive.material);
            }
        }
    }

    auto asset = builder.finish();
    if (asset.hierarchy.entities.at(nodes[prepared.root_nodes.front()]).parent)
        throw std::invalid_argument("Imported root is not a root node");

    return transaction.create<PrefabHandle>([&] { return m_prefabs.create(std::move(asset)); },
                                            [&prefabs = m_prefabs](PrefabHandle handle) { prefabs.destroy(handle); });
}

} // namespace omega::importing
