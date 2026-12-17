#ifndef OMEGA_OPAQUE_MATERIAL_SERIALIZER_HPP
#define OMEGA_OPAQUE_MATERIAL_SERIALIZER_HPP

#include <omega/asset_serializer/asset_reference.hpp>

namespace omega
{

struct OpaqueMaterial;

nlohmann::json serialize_opaque_material(const OpaqueMaterial&, const AssetReferenceWriter&);
OpaqueMaterial deserialize_opaque_material(const nlohmann::json&, const ProjectAssetRegistry&);

} // namespace omega

#endif // OMEGA_OPAQUE_MATERIAL_SERIALIZER_HPP
