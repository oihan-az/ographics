#ifndef OMEGA_PBR_OPAQUE_MATERIAL_ASSET_PERSISTENCE_HPP
#define OMEGA_PBR_OPAQUE_MATERIAL_ASSET_PERSISTENCE_HPP

#include <omega_serialization/asset/asset_serialization_registry.hpp>
#include <omega/material/materials/pbr_opaque_material.hpp>
#include <omega/material/material_handle.hpp>

namespace omega
{

class GraphicsAssetSystem;
AssetSerializer<MaterialHandle<PbrOpaqueMaterial>>
make_pbr_opaque_material_asset_persistence(GraphicsAssetSystem& system);

} // namespace omega

#endif // OMEGA_PBR_OPAQUE_MATERIAL_ASSET_PERSISTENCE_HPP
