#include <omega/component_serializer/serializers/pbr_opaque_renderable_serializer.hpp>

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

} // namespace omega
