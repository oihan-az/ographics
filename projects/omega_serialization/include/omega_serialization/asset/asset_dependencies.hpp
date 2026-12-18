#ifndef OMEGA_ASSET_DEPENDENCIES_HPP
#define OMEGA_ASSET_DEPENDENCIES_HPP

#include <omega_serialization/asset/asset_reference.hpp>
#include <vector>

namespace omega
{

inline void append_asset_dependency(std::vector<PersistentAssetId>& dependencies, const nlohmann::json& value)
{
    if (!value.is_null())
        dependencies.push_back(value.get<PersistentAssetId>());
}

} // namespace omega

#endif // OMEGA_ASSET_DEPENDENCIES_HPP
