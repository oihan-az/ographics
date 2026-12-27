#include <omega_pbr_surface/component_serializer/serializers/pbr_opaque_renderable_serializer.hpp>

#include <omega_serialization/component/component_serialization_registry.hpp>

namespace omega
{

nlohmann::json serialize_pbr_opaque_renderable(const PbrOpaqueRenderable& value,
                                               const ComponentSerializationContext& context)
{
    return {{"mesh", context.serialize_asset(value.mesh)}, {"material", context.serialize_asset(value.material)}};
}

PbrOpaqueRenderable deserialize_pbr_opaque_renderable(const nlohmann::json& data,
                                                      const ComponentSerializationContext& context)
{
    PbrOpaqueRenderable value;
    value.mesh = context.deserialize_asset<MeshHandle>(data.at("mesh"));
    value.material = context.deserialize_asset<MaterialHandle<PbrOpaqueMaterial>>(data.at("material"));
    return value;
}

void register_pbr_opaque_renderable_serializer(ComponentSerializationRegistry& registry)
{
    registry.register_component<PbrOpaqueRenderable>("omega.pbr_opaque_renderable", 1, serialize_pbr_opaque_renderable,
                                                     deserialize_pbr_opaque_renderable);
}

} // namespace omega
