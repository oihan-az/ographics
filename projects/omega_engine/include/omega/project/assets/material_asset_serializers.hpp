#pragma once
#include <omega/asset_serializer/serializers/opaque_material_serializer.hpp>
#include <omega/asset_serializer/serializers/pbr_opaque_material_serializer.hpp>
#include <omega/graphics/assets/graphics_asset_system.hpp>
#include <map>

namespace omega
{
struct MaterialAssetSerializer
{
    std::function<AssetId(GraphicsAssetSystem&, const nlohmann::json&, const ProjectAssetRegistry&, AssetOptions)>
        restore;
    std::function<nlohmann::json(const GraphicsAssetSystem&, AssetId, const AssetReferenceWriter&)> capture;
};

template <typename T, typename Read, typename Write>
MaterialAssetSerializer make_material_asset_serializer(Read read, Write write)
{
    return {[read](GraphicsAssetSystem& assets, const nlohmann::json& data, const ProjectAssetRegistry& registry,
                   AssetOptions options)
            { return AssetId::from(assets.create(read(data, registry), std::move(options))); },
            [write](const GraphicsAssetSystem& assets, AssetId id, const AssetReferenceWriter& reference)
            {
                const auto* value = assets.get(MaterialHandle<T>{id.index, id.generation});
                if (!value)
                    throw std::invalid_argument("Invalid material asset");
                return write(*value, reference);
            }};
}

inline const auto& material_asset_serializers()
{
    static const std::map<ProjectAssetType, MaterialAssetSerializer> serializers{
        {ProjectAssetType::OpaqueMaterial,
         make_material_asset_serializer<OpaqueMaterial>(deserialize_opaque_material, serialize_opaque_material)},
        {ProjectAssetType::PbrOpaqueMaterial, make_material_asset_serializer<PbrOpaqueMaterial>(
                                                  deserialize_pbr_opaque_material, serialize_pbr_opaque_material)}};
    return serializers;
}
} // namespace omega
