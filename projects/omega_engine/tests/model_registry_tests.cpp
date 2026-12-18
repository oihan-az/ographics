#include <omega/model/model_primitive_registry.hpp>
#include <omega/model/model_material_import_registry.hpp>
#include <omega/asset_serializer/serializers/model_serializer.hpp>
#include <omega/project/assets/project_asset_registry.hpp>
#include <omega/core/component/component_system.hpp>
#include <omega/core/entity/entity_system.hpp>
#include <omega/core/event/event_system.hpp>
#include <omega/core/filesystem/temporary_directory.hpp>
#include <omega/core/uuid.hpp>

#include <filesystem>
#include <iostream>
#include <stdexcept>

namespace
{

using namespace omega;

struct CustomSource
{
    float value = 0.0f;
};

struct OtherSource
{
};

struct CustomMaterialTag;
struct OtherMaterialTag;
using CustomHandle = Handle<CustomMaterialTag>;
using OtherHandle = Handle<OtherMaterialTag>;

struct CustomRenderable
{
    MeshHandle mesh;
    CustomHandle material;
};

struct OtherRenderable
{
    MeshHandle mesh;
    OtherHandle material;
};

void require(bool condition, const char* message)
{
    if (!condition)
        throw std::runtime_error(message);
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

void test_primitive_dispatch()
{
    EventSystem events;
    EntitySystem entities(events);
    ComponentSystem components(events, entities);
    ModelPrimitiveRegistry handlers;

    handlers.register_handler<CustomHandle>(
        [](Entity entity, MeshHandle mesh, CustomHandle material, ComponentSystem& components)
        { return components.add(entity, CustomRenderable{mesh, material}); });
    handlers.register_handler<OtherHandle>(
        [](Entity entity, MeshHandle mesh, OtherHandle material, ComponentSystem& components)
        { return components.add(entity, OtherRenderable{mesh, material}); });
    require_rejected(
        [&]
        {
            handlers.register_handler<CustomHandle>([](Entity, MeshHandle, CustomHandle, ComponentSystem&)
                                                    { return true; });
        });

    const Entity first = entities.create_entity();
    const Entity second = entities.create_entity();
    const MeshHandle mesh{5, 2};
    const CustomHandle material{7, 3};
    const OtherHandle other{7, 3};
    require(handlers.instantiate(first, {mesh, AssetId::from(material)}, components), "Custom primitive failed");
    require(handlers.instantiate(second, {mesh, AssetId::from(other)}, components), "Other primitive failed");
    require(!handlers.instantiate(first, {mesh, AssetId::from(MeshHandle{7, 3})}, components),
            "Unregistered primitive dispatched");
    require(!handlers.instantiate(first, {mesh, AssetId::from(CustomHandle{})}, components),
            "Invalid material dispatched");

    events.swap_all_buffers();
    entities.update();
    components.update();
    const auto* renderable = components.get<CustomRenderable>(first);
    require(renderable && renderable->mesh == mesh && renderable->material == material,
            "Custom component lost its typed handles");
    require(!components.has<OtherRenderable>(first) && components.has<OtherRenderable>(second),
            "Different material types sharing a numeric handle were confused");
}

void test_import_registration()
{
    ModelMaterialImportRegistry importers;
    importers.register_importer<CustomSource, CustomHandle>([](const CustomSource&, ModelImportContext&)
                                                            { return CustomHandle{1, 0}; });
    require(importers.contains(typeid(CustomSource)), "Registered import source not found");
    require(!importers.contains(typeid(OtherSource)), "Unregistered import source found");
    require_rejected(
        [&]
        {
            importers.register_importer<CustomSource, OtherHandle>([](const CustomSource&, ModelImportContext&)
                                                                   { return OtherHandle{1, 0}; });
        });
}

void test_type_agnostic_model_serialization()
{
    TemporaryDirectory root;
    ProjectAssetRegistry registry;
    registry.load(root.path());
    const auto mesh_id = generate_uuid();
    const auto custom_id = generate_uuid();
    const auto other_id = generate_uuid();
    const MeshHandle mesh{1, 2};
    const CustomHandle material{3, 4};
    const OtherHandle other{3, 4};
    registry.put({mesh_id, "mesh", "Mesh"});
    registry.put({custom_id, "custom_material", "Custom"});
    registry.put({other_id, "other_material", "Other"});
    registry.bind(mesh_id, AssetId::from(mesh), {"mesh", typeid(MeshHandle)});
    registry.bind(custom_id, AssetId::from(material), {"custom_material", typeid(CustomHandle)});
    registry.bind(other_id, AssetId::from(other), {"other_material", typeid(OtherHandle)});

    LoadedModel model;
    model.meshes.push_back({"Mesh", {{mesh, AssetId::from(material)}, {mesh, AssetId::from(other)}}});
    model.nodes.push_back({.name = "Root", .meshes = {0}});
    model.root_nodes = {0};
    model.references = {AssetId::from(mesh), AssetId::from(material), AssetId::from(other)};

    const auto data = serialize_model(model, [&](AssetId id) { return *registry.find_id(id); });
    require(data.at("meshes").at(0).at("primitives").at(0).at("material") == custom_id,
            "Serialized model did not use persistent identity");

    registry.save();
    ProjectAssetRegistry reopened;
    reopened.load(root.path());
    const MeshHandle new_mesh{11, 12};
    const CustomHandle new_material{13, 14};
    const OtherHandle new_other{13, 14};
    reopened.bind(mesh_id, AssetId::from(new_mesh), {"mesh", typeid(MeshHandle)});
    reopened.bind(custom_id, AssetId::from(new_material), {"custom_material", typeid(CustomHandle)});
    require_rejected([&] { deserialize_model(data, reopened); });
    reopened.bind(other_id, AssetId::from(new_other), {"other_material", typeid(OtherHandle)});

    const auto restored = deserialize_model(data, reopened);
    require(restored.meshes[0].primitives[0].mesh == new_mesh, "Mesh identity was not rebound");
    require(restored.meshes[0].primitives[0].material == AssetId::from(new_material), "Custom material identity lost");
    require(restored.meshes[0].primitives[1].material == AssetId::from(new_other), "Other material identity lost");
    require(restored.references.size() == 3, "Model dependency deduplication failed");
}

} // namespace

int main()
{
    try
    {
        test_primitive_dispatch();
        test_import_registration();
        test_type_agnostic_model_serialization();
        std::cout << "Model registry tests passed\n";
        return 0;
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
