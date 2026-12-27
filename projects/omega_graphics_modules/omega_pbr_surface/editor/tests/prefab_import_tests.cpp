#include <omega_importing/model/model_primitive_registry.hpp>
#include <omega_importing/prefab_import_builder.hpp>

#include <omega_scene/name/name.hpp>
#include <omega/component_serializer/register_component_serializers.hpp>
#include <omega_pbr_surface/runtime.hpp>
#include <omega_shadows/runtime.hpp>
#include <omega_lights/runtime.hpp>
#include <omega_pbr_surface/renderable/pbr_opaque_renderable.hpp>
#include <omega_shadows/shadows/shadow_caster.hpp>
#include <omega_pbr_surface_editor/model/materials/pbr_opaque_model_material.hpp>

#include <iostream>
#include <stdexcept>

namespace
{

using namespace omega;
using namespace omega::importing;

void require(bool condition, const char* message)
{
    if (!condition)
        throw std::runtime_error(message);
}

template <typename F> void reject(F&& execute)
{
    try
    {
        execute();
    }
    catch (const std::exception&)
    {
        return;
    }
    throw std::runtime_error("Expected rejection");
}

struct CustomTag;
using CustomHandle = omega::Handle<CustomTag>;

struct CustomComponent
{
    MeshHandle mesh;
    CustomHandle material;
};

void test_prefab_builder()
{
    ComponentSerializationRegistry serializers;
    register_component_serializers(serializers);
    register_lights_component_serializers(serializers);
    register_shadows_component_serializers(serializers);
    register_pbr_surface_component_serializers(serializers);
    serializers.register_component<CustomComponent>(
        "test.custom", 1,
        [](const CustomComponent& value, const ComponentSerializationContext& context)
        {
            return nlohmann::json{{"mesh", context.serialize_asset(value.mesh)},
                                  {"material", context.serialize_asset(value.material)}};
        },
        [](const nlohmann::json& data, const ComponentSerializationContext& context)
        {
            return CustomComponent{context.deserialize_asset<MeshHandle>(data.at("mesh")),
                                   context.deserialize_asset<CustomHandle>(data.at("material"))};
        });

    ModelPrimitiveRegistry primitives;
    register_pbr_opaque_model_primitive(primitives);
    primitives.register_handler<CustomHandle>(
        [](PrefabImportBuilder& builder, size_t entity, MeshHandle mesh, CustomHandle material)
        { builder.add_component(entity, CustomComponent{mesh, material}); });

    PrefabImportBuilder builder(serializers, "Imported");
    const auto root = builder.add_entity();
    builder.add_component(root, Name{"Imported"});
    builder.add_component(root, Transform{});
    const auto child = builder.add_entity(root);
    const auto other = builder.add_entity(root);
    const MeshHandle mesh{4, 1};
    const MaterialHandle<PbrOpaqueMaterial> pbr{5, 1};
    const CustomHandle custom{6, 1};
    builder.add_component(child, Transform{});
    builder.add_component(other, Transform{});
    primitives.write(builder, child, mesh, ErasedHandle::from(pbr));
    primitives.write(builder, other, mesh, ErasedHandle::from(custom));
    reject([&] { builder.add_component(root, Name{"Duplicate"}); });
    reject([&] { primitives.write(builder, root, mesh, ErasedHandle::from(mesh)); });

    const auto prefab = builder.finish();
    require(prefab.hierarchy.entities.size() == 3 && prefab.references.size() == 3,
            "Hierarchy or deduplicated asset references are wrong");
    const auto& entities = prefab.hierarchy.entities;
    require(entities[child].parent == entities[root].id && entities[other].parent == entities[root].id,
            "Hierarchy parents were lost");
    ComponentSerializationContext context;
    context.read_asset = [&prefab](const auto& id)
    {
        return prefab.references.at(id);
    };
    const auto value = serializers.decode_component<PbrOpaqueRenderable>(entities[child].components, context);
    require(value && value->mesh == mesh && value->material == pbr, "PBR references were not serialized");
    require(serializers.decode_component<ShadowCaster>(entities[child].components).has_value(), "Shadow caster lost");
    const auto alternate = serializers.decode_component<CustomComponent>(entities[other].components, context);
    require(alternate && alternate->mesh == mesh && alternate->material == custom, "Custom dispatch failed");

    PrefabImportBuilder invalid(serializers, "Invalid");
    const auto first = invalid.add_entity();
    const auto second = invalid.add_entity(first);
    invalid.set_parent(first, second);
    reject([&] { invalid.finish(); });
}

} // namespace

int main()
{
    try
    {
        test_prefab_builder();
        std::cout << "Prefab import tests passed\n";
        return 0;
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
