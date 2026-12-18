#ifndef OMEGA_ASSET_REFERENCE_HPP
#define OMEGA_ASSET_REFERENCE_HPP

#include <omega/core/erased_handle.hpp>
#include <nlohmann/json.hpp>

#include <functional>
#include <stdexcept>
#include <string>

namespace omega
{

using PersistentAssetId = std::string;
using AssetReferenceWriter = std::function<PersistentAssetId(ErasedHandle)>;
using AssetReferenceReader = std::function<ErasedHandle(const PersistentAssetId&)>;

template <typename T> nlohmann::json serialize_asset_reference(T handle, const AssetReferenceWriter& write)
{
    if (!handle.is_valid())
        return nullptr;
    if (!write)
        throw std::invalid_argument("No asset reference writer");

    return write(ErasedHandle::from(handle));
}

template <typename T> T deserialize_asset_reference(const nlohmann::json& data, const AssetReferenceReader& read)
{
    if (data.is_null())
        return {};
    if (!read)
        throw std::invalid_argument("No asset reference reader");

    const auto id = data.get<PersistentAssetId>();
    const auto handle = read(id);
    if (handle.type != typeid(T))
        throw std::invalid_argument("Incompatible asset reference: " + id);

    const T result{handle.index, handle.generation};
    if (!result.is_valid())
        throw std::invalid_argument("Invalid asset reference: " + id);

    return result;
}

} // namespace omega

#endif // OMEGA_ASSET_REFERENCE_HPP
