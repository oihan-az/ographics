#include <omega/asset_serializer/register_asset_serializers.hpp>
#include <omega/asset_serializer/serializers/mesh_asset_persistence.hpp>
#include <omega/asset_serializer/serializers/texture_asset_persistence.hpp>
#include <omega/asset_serializer/serializers/opaque_material_asset_persistence.hpp>
#include <omega/asset_serializer/serializers/pbr_opaque_material_asset_persistence.hpp>
#include <omega/asset_serializer/serializers/model_asset_persistence.hpp>
#include <omega/mesh/mesh_handle.hpp>
#include <omega/texture/texture_handle.hpp>
#include <omega/model/model_handle.hpp>
#include <omega/material/materials/pbr_opaque_material.hpp>

namespace omega
{

void register_graphics_asset_serializers(AssetSerializationRegistry& registry, GraphicsAssetSystem& assets)
{
    registry.register_serializer<MeshHandle>("mesh", make_mesh_asset_persistence(assets));
    registry.register_serializer<TextureHandle>("texture", make_texture_asset_persistence(assets));
    registry.register_serializer<MaterialHandle<OpaqueMaterial>>("opaque_material",
                                                                 make_opaque_material_asset_persistence(assets));
    registry.register_serializer<MaterialHandle<PbrOpaqueMaterial>>("pbr_opaque_material",
                                                                    make_pbr_opaque_material_asset_persistence(assets));
}

void register_model_asset_serializer(AssetSerializationRegistry& registry, ModelSystem& models)
{
    registry.register_serializer<ModelHandle>("model", make_model_asset_persistence(models));
}

} // namespace omega
