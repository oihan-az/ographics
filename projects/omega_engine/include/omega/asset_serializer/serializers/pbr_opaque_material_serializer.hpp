#ifndef OMEGA_PBR_OPAQUE_MATERIAL_SERIALIZER_HPP
#define OMEGA_PBR_OPAQUE_MATERIAL_SERIALIZER_HPP

#include <omega/asset_serializer/asset_reference.hpp>

namespace omega
{

struct PbrOpaqueMaterial;

nlohmann::json serialize_pbr_opaque_material(const PbrOpaqueMaterial&, const AssetReferenceWriter&);
PbrOpaqueMaterial deserialize_pbr_opaque_material(const nlohmann::json&, const ProjectAssetRegistry&);

} // namespace omega

#endif // OMEGA_PBR_OPAQUE_MATERIAL_SERIALIZER_HPP
