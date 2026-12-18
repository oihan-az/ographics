#include <omega_graphics/asset_serializer/register_asset_serializers.hpp>
#include <omega_graphics/asset_serializer/serializers/mesh_asset_persistence.hpp>
#include <omega_graphics/asset_serializer/serializers/texture_asset_persistence.hpp>
#include <omega_graphics/mesh/mesh_handle.hpp>
#include <omega_graphics/texture/texture_handle.hpp>

namespace omega
{

void register_graphics_asset_serializers(AssetSerializationRegistry& registry, GraphicsAssetSystem& assets)
{
    registry.register_serializer<MeshHandle>("mesh", make_mesh_asset_persistence(assets));
    registry.register_serializer<TextureHandle>("texture", make_texture_asset_persistence(assets));
}

} // namespace omega
