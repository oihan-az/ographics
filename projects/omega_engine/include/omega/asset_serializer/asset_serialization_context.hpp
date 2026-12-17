#ifndef OMEGA_ASSET_SERIALIZATION_CONTEXT_HPP
#define OMEGA_ASSET_SERIALIZATION_CONTEXT_HPP

#include <omega/asset_serializer/asset_reference.hpp>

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
