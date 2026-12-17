#include <omega/asset_serializer/serializers/model_serializer.hpp>
#include <omega/asset_serializer/serializers/opaque_material_serializer.hpp>
#include <omega/asset_serializer/serializers/pbr_opaque_material_serializer.hpp>
#include <omega/component_serializer/component_serialization_registry.hpp>
#include <omega/component_serializer/register_component_serializers.hpp>
#include <omega/core/filesystem/temporary_directory.hpp>
#include <omega/core/hierarchy/hierarchy_system.hpp>
#include <omega/core/uuid.hpp>
#include <omega/graphics/assets/loading/processed_asset_store.hpp>
#include <omega/model/model_system.hpp>
#include <omega/renderable/pbr_opaque_renderable.hpp>
#include <omega/scene/scene_serializer.hpp>
#include <omega/shadows/shadow_caster.hpp>

#include <array>
#include <cstring>
#include <filesystem>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string_view>

namespace
{

using namespace omega;

void require(bool condition, std::string_view message)
{
    if (!condition)
        throw std::runtime_error(std::string(message));
}

template <typename F> void require_rejected(F action)
{
    try
    {
        action();
    }
    catch (const std::exception&)
    {
        return;
    }
    throw std::runtime_error("Expected operation to be rejected");
}

struct TestWorld
{
    EventSystem events;
    EntitySystem entities{events};
    HierarchySystem hierarchy{events, entities};
    ComponentSystem components{events, entities};

    void update()
    {
        events.swap_all_buffers();
        entities.update();
        hierarchy.update();
        components.update();
    }
};

void test_project_asset_round_trip()
{
    TemporaryDirectory root;
    const auto assets = root.path() / "Assets";
    std::filesystem::create_directories(assets / "Processed");

    ProjectAssetRegistry registry;
    registry.load(assets);
    const auto mesh_id = generate_uuid();
    const auto texture_id = generate_uuid();
    const auto opaque_id = generate_uuid();
    const auto material_id = generate_uuid();
    const auto model_id = generate_uuid();
    const auto mesh_blob = generate_uuid();
    const auto texture_blob = generate_uuid();
    const MeshHandle mesh{3, 1};
    const TextureHandle texture{4, 2};
    const MaterialHandle<OpaqueMaterial> opaque{5, 3};
    const MaterialHandle<PbrOpaqueMaterial> material{6, 4};
    const ModelHandle model_handle{7, 5};

    MeshAsset geometry;
    geometry.vertex_count = 3;
    geometry.vertex_input.bindings.push_back({0, 3 * sizeof(float), ogfx::VertexInputRate::Vertex});
    geometry.vertex_input.attributes.push_back({0, 0, ogfx::Format::RGB32_FLOAT, 0});
    const std::array positions{0.0f, 0.0f, 0.0f, 2.0f, 0.0f, 0.0f, 0.0f, 3.0f, 0.0f};
    geometry.vertex_data.emplace_back(sizeof(positions));
    std::memcpy(geometry.vertex_data.front().data(), positions.data(), sizeof(positions));
    geometry.indices = {0, 1, 2};

    TextureAsset image;
    image.width = 2;
    image.height = 2;
    image.mip_levels = 2;
    image.format = ogfx::Format::RGBA8_SRGB;
    image.subresources.push_back({0, 0, std::vector<std::byte>(16, std::byte{23})});
    image.subresources.push_back({1, 0, std::vector<std::byte>(4, std::byte{42})});

    {
        ProcessedAssetStore local;
        auto temporary = local.store(geometry);
        require(temporary().indices == geometry.indices, "Temporary store regression");
        ProcessedAssetStore::save(registry.blob_path(mesh_blob), geometry);
        ProcessedAssetStore::save(registry.blob_path(texture_blob), image);
    }
    registry.put({mesh_id, ProjectAssetType::Mesh, "Triangle", {}, {{"blob", mesh_blob}, {"policy", "on_demand"}}});
    registry.put(
        {texture_id, ProjectAssetType::Texture, "Albedo", {}, {{"blob", texture_blob}, {"policy", "on_demand"}}});
    registry.bind(mesh_id, AssetId::from(mesh));
    registry.bind(texture_id, AssetId::from(texture));

    const AssetReferenceWriter write = [&](AssetId id) -> PersistentAssetId
    {
        const auto* value = registry.find_id(id);
        require(value != nullptr, "Unbound asset referenced");
        return *value;
    };

    OpaqueMaterial opaque_value;
    opaque_value.base_color_texture = texture;
    opaque_value.alpha_mask = true;
    registry.put(
        {opaque_id, ProjectAssetType::OpaqueMaterial, "Opaque", {}, serialize_opaque_material(opaque_value, write)});
    registry.bind(opaque_id, AssetId::from(opaque));

    PbrOpaqueMaterial pbr;
    pbr.opaque_material = opaque;
    pbr.roughness_factor = 0.25f;
    pbr.normal_texture = texture;
    registry.put(
        {material_id, ProjectAssetType::PbrOpaqueMaterial, "PBR", {}, serialize_pbr_opaque_material(pbr, write)});
    registry.bind(material_id, AssetId::from(material));

    LoadedModel model;
    model.name = "Triangle model";
    model.meshes.push_back({"Triangle", {{mesh, material}}});
    model.nodes.push_back({.name = "Root", .local_transform = {}, .meshes = {0}, .children = {}});
    model.root_nodes = {0};
    model.references = {AssetId::from(mesh), AssetId::from(texture), AssetId::from(opaque), AssetId::from(material)};
    registry.put({model_id, ProjectAssetType::Model, model.name, "template:test", serialize_model(model, write)});
    registry.bind(model_id, AssetId::from(model_handle));
    registry.save();

    ComponentSerializationRegistry serializers;
    register_component_serializers(serializers);
    TestWorld source;
    Scene scene;
    const Entity entity = source.entities.create_entity();
    scene.track(entity);
    PbrOpaqueRenderable renderable;
    renderable.mesh = mesh;
    renderable.material = material;
    require(source.components.add(entity, renderable), "Could not add renderable");
    require(source.components.add(entity, ShadowCaster{}), "Could not add shadow caster");
    source.update();

    const auto captured = SceneSerializer::capture(scene, source.entities, source.components, source.hierarchy,
                                                   serializers, {.assets = &registry});
    const auto& data = captured.entities.front().components.at("omega.pbr_opaque_renderable").data;
    require(data.at("mesh") == mesh_id && data.at("material") == material_id, "Scene stored runtime handles");

    const auto relocated = root.path() / "RelocatedAssets";
    std::filesystem::rename(assets, relocated);
    ProjectAssetRegistry reopened;
    reopened.load(relocated);
    require(!reopened.find_handle(mesh_id), "Runtime handles leaked across sessions");
    require(reopened.find_source("template:test")->id == model_id, "Template asset identity lost");

    const MeshHandle new_mesh{101, 9};
    const TextureHandle new_texture{102, 8};
    const MaterialHandle<OpaqueMaterial> new_opaque{103, 7};
    const MaterialHandle<PbrOpaqueMaterial> new_material{104, 6};
    reopened.bind(mesh_id, AssetId::from(new_mesh));
    reopened.bind(texture_id, AssetId::from(new_texture));
    reopened.bind(opaque_id, AssetId::from(new_opaque));
    reopened.bind(material_id, AssetId::from(new_material));
    require_rejected([&] { reopened.resolve<TextureHandle>(mesh_id); });
    require_rejected([&] { reopened.blob_path("../escape"); });

    {
        const auto loaded = ProcessedAssetStore::open_mesh(reopened.blob_path(mesh_blob));
        require(same_metadata(loaded.metadata, describe_mesh(geometry)), "Mesh metadata mismatch");
        require(loaded.metadata.bounds && loaded.metadata.bounds->maximum[1] == 3.0f, "Mesh bounds lost");
        require(loaded.source().vertex_data == geometry.vertex_data, "Mesh data mismatch");
        std::vector<std::byte> bytes(sizeof(uint32_t));
        loaded.source.ranges()->read(1, sizeof(uint32_t), bytes);
        uint32_t index = 0;
        std::memcpy(&index, bytes.data(), bytes.size());
        require(index == 1, "Mesh index range mismatch");
    }
    {
        const auto loaded = ProcessedAssetStore::open_texture(reopened.blob_path(texture_blob));
        require(same_metadata(loaded.metadata, describe_texture(image)), "Texture metadata mismatch");
        require(loaded.source().subresources[1].data == image.subresources[1].data, "Texture data mismatch");
        std::array<std::byte, 2> bytes{};
        loaded.source.ranges()->read(1, 1, bytes);
        require(bytes[0] == std::byte{42} && bytes[1] == std::byte{42}, "Texture range mismatch");
    }
    require(std::filesystem::exists(reopened.blob_path(mesh_blob)), "Persistent file was deleted by range source");
    require(std::filesystem::exists(reopened.blob_path(texture_blob)), "Persistent texture was deleted");

    const auto restored_opaque = deserialize_opaque_material(reopened.find(opaque_id)->data, reopened);
    const auto restored_pbr = deserialize_pbr_opaque_material(reopened.find(material_id)->data, reopened);
    require(restored_opaque.base_color_texture == new_texture && restored_opaque.alpha_mask,
            "Opaque material mismatch");
    require(restored_pbr.opaque_material == new_opaque && restored_pbr.normal_texture == new_texture &&
                restored_pbr.roughness_factor == 0.25f,
            "PBR material mismatch");
    const auto restored_model = deserialize_model(reopened.find(model_id)->data, reopened);
    require(restored_model.meshes.front().primitives.front().mesh == new_mesh &&
                restored_model.meshes.front().primitives.front().material == new_material &&
                restored_model.references.size() == 4,
            "Model references mismatch");

    TestWorld target;
    const auto restored_scene = SceneSerializer::instantiate(captured, target.entities, target.components,
                                                             target.hierarchy, serializers, {.assets = &reopened});
    target.update();
    const Entity restored_entity = restored_scene.entities().begin()->first;
    const auto* restored_renderable = target.components.get<PbrOpaqueRenderable>(restored_entity);
    require(restored_renderable && restored_renderable->mesh == new_mesh &&
                restored_renderable->material == new_material,
            "Scene did not resolve persistent asset IDs");
    require(target.components.get<ShadowCaster>(restored_entity) != nullptr, "Shadow caster lost");

    auto bad = *reopened.find(material_id);
    bad.data["roughness_factor"] = std::numeric_limits<float>::quiet_NaN();
    require_rejected([&] { reopened.put(bad); });
    std::filesystem::resize_file(reopened.blob_path(mesh_blob), 12);
    require_rejected([&] { ProcessedAssetStore::open_mesh(reopened.blob_path(mesh_blob)); });
}

} // namespace

int main()
{
    try
    {
        test_project_asset_round_trip();
        std::cout << "Project asset tests passed\n";
        return 0;
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
