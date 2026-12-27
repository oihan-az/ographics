#include <omega_opaque_material/asset_serializer/serializers/opaque_material_asset_persistence.hpp>
#include <omega_graphics/asset_serializer/serializers/material_asset_persistence.hpp>
#include <omega_opaque_material/asset_serializer/serializers/opaque_material_serializer.hpp>
#include <omega_serialization/asset/asset_dependencies.hpp>
#include <omega_opaque_material/material/materials/opaque_material.hpp>

namespace omega
{

AssetSerializer<MaterialHandle<OpaqueMaterial>> make_opaque_material_asset_persistence(GraphicsAssetSystem& assets)
{
    return make_material_asset_persistence<OpaqueMaterial>(
        assets, deserialize_opaque_material, serialize_opaque_material,
        [](const nlohmann::json& data)
        {
            std::vector<PersistentAssetId> dependencies;
            append_asset_dependency(dependencies, data.at("base_color_texture"));
            return dependencies;
        });
}

} // namespace omega
