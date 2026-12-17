#include <omega/component_serializer/serializers/pbr_opaque_renderable_serializer.hpp>
#include <omega/asset_serializer/asset_reference.hpp>

#include <stdexcept>

namespace omega
{

nlohmann::json serialize_pbr_opaque_renderable(const PbrOpaqueRenderable& value,
                                               const ComponentSerializationContext& context)
{
    if (!context.assets && !context.write_asset)
        throw std::invalid_argument("Renderable serialization requires a project asset registry or writer");

    const AssetReferenceWriter write = [&](AssetId handle) -> PersistentAssetId
    {
        if (context.write_asset)
            return context.write_asset(handle);

        const auto* id = context.assets->find_id(handle);
        if (!id)
            throw std::invalid_argument("Renderable references an asset without a persistent identity");

        return *id;
    };
    return {{"mesh", serialize_asset_reference(value.mesh, write)},
            {"material", serialize_asset_reference(value.material, write)}};
}

PbrOpaqueRenderable deserialize_pbr_opaque_renderable(const nlohmann::json& data,
                                                      const ComponentSerializationContext& context)
{
    if (!context.assets)
        throw std::invalid_argument("Renderable deserialization requires a project asset registry");

    PbrOpaqueRenderable value;
    value.mesh = deserialize_asset_reference<MeshHandle>(data.at("mesh"), *context.assets);
    value.material =
        deserialize_asset_reference<MaterialHandle<PbrOpaqueMaterial>>(data.at("material"), *context.assets);
    return value;
}

} // namespace omega
