#include <omega/project/assets/project_asset_system.hpp>
#include <omega_serialization/asset/component_asset_references.hpp>
#include <map>
#include <omega_opaque_material/asset_serializer/serializers/opaque_material_serializer.hpp>
#include <omega_pbr_surface/asset_serializer/serializers/pbr_opaque_material_serializer.hpp>
#include <omega_serialization/component/component_serialization_registry.hpp>
#include <omega/component_serializer/register_component_serializers.hpp>
#include <omega_pbr/pipelines/pbr_pipeline/pbr_runtime_module.hpp>
#include <omega/core/filesystem/temporary_directory.hpp>
#include <omega_ecs/hierarchy/hierarchy_system.hpp>
#include <omega/core/uuid.hpp>
#include <omega_graphics/assets/loading/processed_asset_store.hpp>
#include <omega_pbr_surface/renderable/pbr_opaque_renderable.hpp>
#include <omega_scene/scene/scene_serializer.hpp>
#include <omega_shadows/shadows/shadow_caster.hpp>

#include <array>
#include <cstring>
#include <filesystem>
#include <fstream>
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

    PersistentAssetRegistry registry;
    registry.load(assets);
    const auto mesh_id = generate_uuid();
    const auto texture_id = generate_uuid();
    const auto opaque_id = generate_uuid();
    const auto material_id = generate_uuid();
    const auto mesh_blob = generate_uuid();
    const auto texture_blob = generate_uuid();
    const MeshHandle mesh{3, 1};
    const TextureHandle texture{4, 2};
    const MaterialHandle<OpaqueMaterial> opaque{5, 3};
    const MaterialHandle<PbrOpaqueMaterial> material{6, 4};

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

        const auto verify_headers =
            [&](const std::filesystem::path& path, uint32_t magic, uint32_t previous_magic, const auto& read)
        {
            std::array<uint32_t, 2> header{};
            {
                std::ifstream input(path, std::ios::binary);
                require(static_cast<bool>(input.read(reinterpret_cast<char*>(header.data()), sizeof(header))),
                        "Could not read the processed asset header");
            }
            require(header == std::array<uint32_t, 2>{magic, 1}, "New processed assets should use version 1");

            const auto older = assets / path.filename();
            std::filesystem::copy_file(path, older);
            const auto set_header = [&](std::array<uint32_t, 2> replacement)
            {
                std::fstream output(older, std::ios::in | std::ios::out | std::ios::binary);
                require(static_cast<bool>(
                            output.write(reinterpret_cast<const char*>(replacement.data()), sizeof(replacement))),
                        "Could not update the test header");
            };

            set_header({previous_magic, 2});
            read(older);
            set_header({previous_magic, 1});
            require_rejected([&] { read(older); });
        };

        verify_headers(registry.blob_path(mesh_blob), 0x4f4d474d, 0x4f4d4d53,
                       [&](const auto& path)
                       {
                           require(ProcessedAssetStore::open_mesh(path).source().indices == geometry.indices,
                                   "Previous processed mesh should still load");
                       });
        verify_headers(registry.blob_path(texture_blob), 0x4f4d4754, 0x4f4d5458,
                       [&](const auto& path)
                       {
                           require(ProcessedAssetStore::open_texture(path).source().width == image.width,
                                   "Previous processed texture should still load");
                       });
    }
    registry.put({mesh_id, "mesh", "Triangle", {}, {{"blob", mesh_blob}, {"policy", "on_demand"}}});
    registry.put({texture_id, "texture", "Albedo", {}, {{"blob", texture_blob}, {"policy", "on_demand"}}});
    registry.bind(mesh_id, ErasedHandle::from(mesh), {"mesh", typeid(decltype(mesh))});
    registry.bind(texture_id, ErasedHandle::from(texture), {"texture", typeid(decltype(texture))});

    const AssetReferenceWriter write = [&](ErasedHandle id) -> PersistentAssetId
    {
        const auto* value = registry.find_id(id);
        require(value != nullptr, "Unbound asset referenced");
        return *value;
    };

    OpaqueMaterial opaque_value;
    opaque_value.base_color_texture = texture;
    opaque_value.alpha_mask = true;
    registry.put({opaque_id, "opaque_material", "Opaque", {}, serialize_opaque_material(opaque_value, write)});
    registry.bind(opaque_id, ErasedHandle::from(opaque), {"opaque_material", typeid(decltype(opaque))});

    PbrOpaqueMaterial pbr;
    pbr.opaque_material = opaque;
    pbr.roughness_factor = 0.25f;
    pbr.normal_texture = texture;
    registry.put({material_id, "pbr_opaque_material", "PBR", {}, serialize_pbr_opaque_material(pbr, write)});
    registry.bind(material_id, ErasedHandle::from(material), {"pbr_opaque_material", typeid(decltype(material))});

    registry.save();

    ComponentSerializationRegistry serializers;
    register_component_serializers(serializers);
    register_pbr_component_serializers(serializers);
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
                                                   serializers, make_component_serialization_context(registry));
    const auto& data = captured.entities.front().components.at("omega.pbr_opaque_renderable").data;
    require(data.at("mesh") == mesh_id && data.at("material") == material_id, "Scene stored runtime handles");

    const auto relocated = root.path() / "RelocatedAssets";
    std::filesystem::rename(assets, relocated);
    PersistentAssetRegistry reopened;
    reopened.load(relocated);
    require(!reopened.find_handle(mesh_id), "Runtime handles leaked across sessions");

    const MeshHandle new_mesh{101, 9};
    const TextureHandle new_texture{102, 8};
    const MaterialHandle<OpaqueMaterial> new_opaque{103, 7};
    const MaterialHandle<PbrOpaqueMaterial> new_material{104, 6};
    reopened.bind(mesh_id, ErasedHandle::from(new_mesh), {"mesh", typeid(decltype(new_mesh))});
    reopened.bind(texture_id, ErasedHandle::from(new_texture), {"texture", typeid(decltype(new_texture))});
    reopened.bind(opaque_id, ErasedHandle::from(new_opaque), {"opaque_material", typeid(decltype(new_opaque))});
    reopened.bind(material_id, ErasedHandle::from(new_material),
                  {"pbr_opaque_material", typeid(decltype(new_material))});
    require_rejected([&] { reopened.resolve<TextureHandle>(mesh_id); });
    require_rejected([&] { reopened.bind(mesh_id, ErasedHandle::from(new_texture), {"mesh", typeid(MeshHandle)}); });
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

    const auto restored_opaque =
        deserialize_opaque_material(reopened.find(opaque_id)->data, reopened.reference_reader());
    const auto restored_pbr =
        deserialize_pbr_opaque_material(reopened.find(material_id)->data, reopened.reference_reader());
    require(restored_opaque.base_color_texture == new_texture && restored_opaque.alpha_mask,
            "Opaque material mismatch");
    require(restored_pbr.opaque_material == new_opaque && restored_pbr.normal_texture == new_texture &&
                restored_pbr.roughness_factor == 0.25f,
            "PBR material mismatch");
    TestWorld target;
    const auto restored_scene =
        SceneSerializer::instantiate(captured, target.entities, target.components, target.hierarchy, serializers,
                                     make_component_serialization_context(reopened));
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

// A type with no engine graphics or model dependency. It exercises the same
// project infrastructure without introducing any new production dispatch cases
struct TestAssetHandle
{
    uint32_t index;
    uint32_t generation;
};

struct TestAsset
{
    std::string name;
    uint64_t revision = 0;
    std::optional<ErasedHandle> dependency;
    int retained = 0;
};

void test_generic_asset_persistence()
{
    TemporaryDirectory root;
    const auto directory = root.path() / "Assets";
    std::filesystem::create_directories(directory);
    std::map<uint32_t, TestAsset> values;
    uint32_t next = 1;
    const auto create = [&](std::string name, std::optional<ErasedHandle> dependency = {})
    {
        const auto index = next++;
        values.emplace(index, TestAsset{std::move(name), 0, dependency, 0});
        return TestAssetHandle{index, 1};
    };
    AssetSerializer<TestAssetHandle> entry;
    entry.inspect = [&](TestAssetHandle id) -> std::optional<AssetRuntimeState>
    {
        const auto it = values.find(id.index);
        if (it == values.end())
            return std::nullopt;
        return AssetRuntimeState{it->second.name, it->second.revision};
    };
    entry.rename = [&](TestAssetHandle id, std::string name)
    {
        values.at(id.index).name = std::move(name);
        return true;
    };
    entry.retain = [&](TestAssetHandle id)
    {
        ++values.at(id.index).retained;
        return true;
    };
    entry.release = [&](TestAssetHandle id)
    {
        --values.at(id.index).retained;
    };
    entry.dependencies = [](const nlohmann::json& data)
    {
        std::vector<PersistentAssetId> result;
        if (!data.at("dependency").is_null())
            result.push_back(data.at("dependency").get<PersistentAssetId>());
        return result;
    };
    entry.capture = [&](TestAssetHandle id, const PersistentAssetDesc*, bool, const AssetSerializationContext& context)
    {
        const auto dependency = values.at(id.index).dependency;
        nlohmann::json data = nullptr;
        if (dependency)
            data = context.write_asset(*dependency);
        return nlohmann::json{{"dependency", data}};
    };
    entry.restore = [&](const PersistentAssetDesc& desc, const PersistentAssetRegistry& registry)
    {
        std::optional<ErasedHandle> dependency;
        if (!desc.data.at("dependency").is_null())
        {
            dependency = registry.find_handle(desc.data.at("dependency").get<PersistentAssetId>());
            require(dependency.has_value(), "Dependency not restored first");
        }
        return create(desc.name, dependency);
    };
    bool fail_finalize = false;
    entry.finalize = [&](TestAssetHandle, const PersistentAssetDesc&)
    {
        if (fail_finalize)
            throw std::runtime_error("Injected restoration failure");
    };
    entry.reset = [](TestAssetHandle) {};
    entry.destroy = [&](TestAssetHandle id)
    {
        values.erase(id.index);
    };
    AssetSerializationRegistry serializers;
    serializers.register_serializer<TestAssetHandle>("test.custom", entry);
    require_rejected([&] { serializers.register_serializer<TestAssetHandle>("duplicate", entry); });
    const auto leaf = ErasedHandle::from(create("Leaf"));
    const auto parent = ErasedHandle::from(create("Parent", leaf));
    const auto unrelated = ErasedHandle::from(create("Unrelated pending"));
    PersistentAssetId parent_id, leaf_id;
    {
        ProjectAssetSystem project(serializers);
        project.open(directory);
        const std::array pending{parent, unrelated};
        project.register_assets(pending);
        require(project.has_changes() && project.is_pending(parent), "Pending registration not dirty");
        const auto staged_id = *project.registry().find_id(parent);
        parent_id = project.persist(parent);
        require(staged_id == parent_id, "Pending UUID changed");
        leaf_id = *project.registry().find_id(leaf);
        PersistentAssetRegistry durable;
        durable.load(directory);
        require(durable.entries().size() == 2, "Unrelated pending asset was saved");
        require(project.has_changes(), "Unrelated pending asset lost dirty state");
        project.save();
        require(!project.has_changes(), "Save did not clear dirty state");
        project.rename(parent, "Renamed");
        require(project.has_changes(), "Rename did not mark dirty");
        project.rename(parent, "Parent");
        require(!project.has_changes(), "Reverted rename remained dirty");
        values.at(parent.index).revision++;
        require(project.has_changes(), "Revision did not mark dirty");
        project.save();
        require(!project.has_changes(), "Revision was not recorded");
        values.at(leaf.index).dependency = parent;
        require_rejected([&] { project.persist(parent); });
        values.at(leaf.index).dependency.reset();

        auto remove_leaf = project.membership_edit({leaf_id}, {});
        require_rejected([&] { remove_leaf(false); });
        require(project.registry().find_handle(leaf_id) == leaf, "Failed deletion removed a shared asset");

        const auto check_dependency_label = [&](const std::string& expected)
        {
            try
            {
                project.require_removable(std::span{&leaf_id, 1}, {});
            }
            catch (const std::runtime_error& error)
            {
                require(error.what() == "Asset is referenced by " + expected, "Unexpected dependency label");
                return;
            }
            throw std::runtime_error("Expected the dependent asset to block removal");
        };
        project.rename(parent, "Unsaved name");
        check_dependency_label("Unsaved name");
        values.at(parent.index).name = "";
        check_dependency_label("test.custom #" + std::to_string(parent.index));
        project.rename(parent, "Parent");

        auto blocked =
            project.membership_edit({parent_id}, [](auto) { throw std::runtime_error("Asset is used by the scene"); });
        require_rejected([&] { blocked(false); });
        require(project.registry().find_handle(parent_id) == parent, "Scene rejection modified the registry");

        auto batch = project.membership_edit({parent_id, leaf_id}, {});
        require(batch(false), "Could not remove complete asset batch");
        require(project.is_detached(parent) && project.is_detached(leaf) && project.has_changes(),
                "Removal did not detach both assets and mark the project dirty");
        require(values.at(parent.index).retained == 1 && values.at(leaf.index).retained == 1,
                "History did not keep removed assets alive");
        project.save();
        durable.load(directory);
        require(!durable.find(parent_id) && !durable.find(leaf_id) && !project.has_changes(),
                "Save did not persist removals");
        require(batch(true), "Could not restore a saved deletion");
        require(project.registry().find_handle(parent_id) == parent &&
                    project.registry().find_handle(leaf_id) == leaf && project.has_changes(),
                "Restoration changed identities or failed to mark the project dirty");
        project.save();
    }
    require(values.at(parent.index).retained == 0 && values.at(leaf.index).retained == 0, "Project references leaked");
    values.clear();
    fail_finalize = true;
    {
        ProjectAssetSystem project(serializers);
        require_rejected([&] { project.open(directory); });
        require(!project.is_open() && values.empty(), "Failed restoration leaked assets");
    }
    fail_finalize = false;
    {
        ProjectAssetSystem project(serializers);
        project.open(directory);
        const auto restored_parent = *project.registry().find_handle(parent_id);
        const auto restored_leaf = *project.registry().find_handle(leaf_id);
        require(values.at(restored_parent.index).dependency == restored_leaf, "Custom dependency identity lost");
        require(!project.has_changes(), "Restored custom assets are dirty");
    }
    values.clear();
    PersistentAssetRegistry invalid;
    invalid.load(directory);
    auto desc = *invalid.find(leaf_id);
    desc.data["dependency"] = parent_id;
    invalid.put(desc);
    invalid.save();
    ProjectAssetSystem project(serializers);
    require_rejected([&] { project.open(directory); });
    require(values.empty() && !project.is_open(), "Cyclic graph mutated runtime state");
}

} // namespace

int main()
{
    try
    {
        test_project_asset_round_trip();
        test_generic_asset_persistence();
        std::cout << "Project asset tests passed\n";
        return 0;
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
