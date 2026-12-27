#include <omega_pbr_surface/asset_serializer/serializers/pbr_opaque_material_asset_persistence.hpp>
#include <omega_graphics/asset_serializer/serializers/material_asset_persistence.hpp>
#include <omega_pbr_surface/asset_serializer/serializers/pbr_opaque_material_serializer.hpp>
#include <omega_serialization/asset/asset_dependencies.hpp>
#include <omega_pbr_surface/material/materials/pbr_opaque_material.hpp>

namespace omega
{

AssetSerializer<MaterialHandle<PbrOpaqueMaterial>>
make_pbr_opaque_material_asset_persistence(GraphicsAssetSystem& assets)
{
    return make_material_asset_persistence<PbrOpaqueMaterial>(
        assets, deserialize_pbr_opaque_material, serialize_pbr_opaque_material,
        [](const nlohmann::json& data)
        {
            std::vector<PersistentAssetId> dependencies;
            append_asset_dependency(dependencies, data.at("opaque_material"));
            append_asset_dependency(dependencies, data.at("metallic_roughness_texture"));
            append_asset_dependency(dependencies, data.at("normal_texture"));
            append_asset_dependency(dependencies, data.at("occlusion_texture"));
            append_asset_dependency(dependencies, data.at("emissive_texture"));
            return dependencies;
        });
}

} // namespace omega
