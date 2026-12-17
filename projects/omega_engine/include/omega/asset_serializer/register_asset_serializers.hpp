#ifndef OMEGA_REGISTER_ASSET_SERIALIZERS_HPP
#define OMEGA_REGISTER_ASSET_SERIALIZERS_HPP

namespace omega
{

class AssetSerializationRegistry;
class GraphicsAssetSystem;
class ModelSystem;

void register_graphics_asset_serializers(AssetSerializationRegistry& registry, GraphicsAssetSystem& assets);
void register_model_asset_serializer(AssetSerializationRegistry& registry, ModelSystem& models);

} // namespace omega

#endif // OMEGA_REGISTER_ASSET_SERIALIZERS_HPP
