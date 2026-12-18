#ifndef OMEGA_REGISTER_ASSET_SERIALIZERS_HPP
#define OMEGA_REGISTER_ASSET_SERIALIZERS_HPP

namespace omega
{

class AssetSerializationRegistry;
class GraphicsAssetSystem;

void register_graphics_asset_serializers(AssetSerializationRegistry& registry, GraphicsAssetSystem& assets);

} // namespace omega

#endif // OMEGA_REGISTER_ASSET_SERIALIZERS_HPP
