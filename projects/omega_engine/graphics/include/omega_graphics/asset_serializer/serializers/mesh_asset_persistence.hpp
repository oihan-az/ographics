#ifndef OMEGA_MESH_ASSET_PERSISTENCE_HPP
#define OMEGA_MESH_ASSET_PERSISTENCE_HPP

#include <omega_serialization/asset/asset_serialization_registry.hpp>
#include <omega_graphics/mesh/mesh_handle.hpp>

namespace omega
{

class GraphicsAssetSystem;
AssetSerializer<MeshHandle> make_mesh_asset_persistence(GraphicsAssetSystem& system);

} // namespace omega

#endif // OMEGA_MESH_ASSET_PERSISTENCE_HPP
