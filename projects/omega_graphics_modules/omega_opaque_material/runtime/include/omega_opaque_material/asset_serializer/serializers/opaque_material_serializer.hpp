#ifndef OMEGA_OPAQUE_MATERIAL_SERIALIZER_HPP
#define OMEGA_OPAQUE_MATERIAL_SERIALIZER_HPP

#include <omega_serialization/asset/asset_reference.hpp>

namespace omega
{

struct OpaqueMaterial;

nlohmann::json serialize_opaque_material(const OpaqueMaterial&, const AssetReferenceWriter&);
OpaqueMaterial deserialize_opaque_material(const nlohmann::json&, const AssetReferenceReader&);

} // namespace omega

#endif // OMEGA_OPAQUE_MATERIAL_SERIALIZER_HPP
