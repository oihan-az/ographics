#ifndef OMEGA_PBR_OPAQUE_MATERIAL_SERIALIZER_HPP
#define OMEGA_PBR_OPAQUE_MATERIAL_SERIALIZER_HPP

#include <omega_serialization/asset/asset_reference.hpp>

namespace omega
{

struct PbrOpaqueMaterial;

nlohmann::json serialize_pbr_opaque_material(const PbrOpaqueMaterial&, const AssetReferenceWriter&);
PbrOpaqueMaterial deserialize_pbr_opaque_material(const nlohmann::json&, const AssetReferenceReader&);

} // namespace omega

#endif // OMEGA_PBR_OPAQUE_MATERIAL_SERIALIZER_HPP
