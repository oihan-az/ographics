#ifndef OMEGA_ASSET_REFERENCE_HPP
#define OMEGA_ASSET_REFERENCE_HPP

#include <omega/project/assets/project_asset_registry.hpp>

#include <functional>

namespace omega
{

using AssetReferenceWriter = std::function<PersistentAssetId(AssetId)>;

template <typename T> nlohmann::json serialize_asset_reference(T handle, const AssetReferenceWriter& write)
{
    if (!handle.is_valid())
        return nullptr;

    return write(AssetId::from(handle));
}

template <typename T> T deserialize_asset_reference(const nlohmann::json& data, const ProjectAssetRegistry& registry)
{
    if (data.is_null())
        return {};

    return registry.resolve<T>(data.get<PersistentAssetId>());
}

} // namespace omega

#endif // OMEGA_ASSET_REFERENCE_HPP
