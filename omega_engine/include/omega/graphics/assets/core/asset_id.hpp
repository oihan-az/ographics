#ifndef OMEGA_GRAPHICS_ASSET_ID_HPP
#define OMEGA_GRAPHICS_ASSET_ID_HPP

#include <cstdint>
#include <cstddef>
#include <functional>
#include <typeindex>

namespace omega
{

struct AssetId
{
    std::type_index type = typeid(void);
    uint32_t index = 0;
    uint32_t generation = 0;
    bool operator==(const AssetId&) const = default;

    template <typename THandle> static AssetId from(THandle handle)
    {
        return {typeid(THandle), handle.index, handle.generation};
    }
};

struct AssetIdHash
{
    size_t operator()(const AssetId& id) const noexcept
    {
        return id.type.hash_code() ^ std::hash<uint64_t>{}((uint64_t(id.generation) << 32) | id.index);
    }
};

} // namespace omega

#endif // OMEGA_GRAPHICS_ASSET_ID_HPP
