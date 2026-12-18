#ifndef OMEGA_TEXTURE_ASSET_PERSISTENCE_HPP
#define OMEGA_TEXTURE_ASSET_PERSISTENCE_HPP

#include <omega_serialization/asset/asset_serialization_registry.hpp>
#include <omega_graphics/texture/texture_handle.hpp>

namespace omega
{

class GraphicsAssetSystem;
AssetSerializer<TextureHandle> make_texture_asset_persistence(GraphicsAssetSystem& system);

} // namespace omega

#endif // OMEGA_TEXTURE_ASSET_PERSISTENCE_HPP
