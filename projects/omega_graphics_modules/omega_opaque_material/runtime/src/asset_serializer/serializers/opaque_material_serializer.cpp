#include <omega_opaque_material/asset_serializer/serializers/opaque_material_serializer.hpp>
#include <omega_opaque_material/material/materials/opaque_material.hpp>
#include <omega_serialization/json/json_math.hpp>

namespace omega
{

nlohmann::json serialize_opaque_material(const OpaqueMaterial& value, const AssetReferenceWriter& write)
{
    return {
        {"base_color_factor", vector4_to_json(value.base_color_factor)},
        {"base_color_texture", serialize_asset_reference(value.base_color_texture, write)},
        {"alpha_mask", value.alpha_mask},
        {"alpha_cutoff", value.alpha_cutoff},
    };
}

OpaqueMaterial deserialize_opaque_material(const nlohmann::json& data, const AssetReferenceReader& read)
{
    return {
        .base_color_factor = vector4_from_json(data.at("base_color_factor")),
        .base_color_texture = deserialize_asset_reference<TextureHandle>(data.at("base_color_texture"), read),
        .alpha_mask = data.at("alpha_mask").get<bool>(),
        .alpha_cutoff = json_float(data.at("alpha_cutoff")),
    };
}

} // namespace omega
