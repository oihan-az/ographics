#ifndef OMEGA_MODEL_SERIALIZER_HPP
#define OMEGA_MODEL_SERIALIZER_HPP

#include <omega/asset_serializer/asset_reference.hpp>

namespace omega
{

struct LoadedModel;

nlohmann::json serialize_model(const LoadedModel&, const AssetReferenceWriter&);
LoadedModel deserialize_model(const nlohmann::json&, const ProjectAssetRegistry&);

} // namespace omega

#endif // OMEGA_MODEL_SERIALIZER_HPP
