#include <omega/asset_serializer/serializers/pbr_opaque_material_serializer.hpp>
#include <omega/material/materials/pbr_opaque_material.hpp>
#include <omega/serialization/json_math.hpp>

namespace omega
{

nlohmann::json serialize_pbr_opaque_material(const PbrOpaqueMaterial& value, const AssetReferenceWriter& write)
{
    return {
        {"opaque_material", serialize_asset_reference(value.opaque_material, write)},
        {"metallic_factor", value.metallic_factor},
        {"roughness_factor", value.roughness_factor},
        {"metallic_roughness_texture", serialize_asset_reference(value.metallic_roughness_texture, write)},
        {"normal_texture", serialize_asset_reference(value.normal_texture, write)},
        {"normal_scale", value.normal_scale},
        {"occlusion_texture", serialize_asset_reference(value.occlusion_texture, write)},
        {"occlusion_strength", value.occlusion_strength},
        {"emissive_factor", vector3_to_json(value.emissive_factor)},
        {"emissive_texture", serialize_asset_reference(value.emissive_texture, write)},
    };
}

PbrOpaqueMaterial deserialize_pbr_opaque_material(const nlohmann::json& data, const ProjectAssetRegistry& registry)
{
    return {
        .opaque_material =
            deserialize_asset_reference<MaterialHandle<OpaqueMaterial>>(data.at("opaque_material"), registry),
        .metallic_factor = json_float(data.at("metallic_factor")),
        .roughness_factor = json_float(data.at("roughness_factor")),
        .metallic_roughness_texture =
            deserialize_asset_reference<TextureHandle>(data.at("metallic_roughness_texture"), registry),
        .normal_texture = deserialize_asset_reference<TextureHandle>(data.at("normal_texture"), registry),
        .normal_scale = json_float(data.at("normal_scale")),
        .occlusion_texture = deserialize_asset_reference<TextureHandle>(data.at("occlusion_texture"), registry),
        .occlusion_strength = json_float(data.at("occlusion_strength")),
        .emissive_factor = vector3_from_json(data.at("emissive_factor")),
        .emissive_texture = deserialize_asset_reference<TextureHandle>(data.at("emissive_texture"), registry),
    };
}

} // namespace omega
