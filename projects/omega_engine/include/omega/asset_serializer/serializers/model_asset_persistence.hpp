#ifndef OMEGA_MODEL_ASSET_PERSISTENCE_HPP
#define OMEGA_MODEL_ASSET_PERSISTENCE_HPP

#include <omega/asset_serializer/asset_serialization_registry.hpp>
#include <omega/model/model_handle.hpp>

namespace omega
{

class ModelSystem;
AssetSerializer<ModelHandle> make_model_asset_persistence(ModelSystem& system);

} // namespace omega

#endif // OMEGA_MODEL_ASSET_PERSISTENCE_HPP
