#ifndef OMEGA_ASSET_SERIALIZATION_CONTEXT_HPP
#define OMEGA_ASSET_SERIALIZATION_CONTEXT_HPP

#include <omega_serialization/asset/asset_reference.hpp>

#include <filesystem>
#include <utility>

namespace omega
{

// Both operations belong to the active persistence transaction
struct AssetSerializationContext
{
    AssetReferenceWriter write_asset;
    std::function<std::pair<PersistentAssetId, std::filesystem::path>()> create_blob;
};

} // namespace omega

#endif // OMEGA_ASSET_SERIALIZATION_CONTEXT_HPP
