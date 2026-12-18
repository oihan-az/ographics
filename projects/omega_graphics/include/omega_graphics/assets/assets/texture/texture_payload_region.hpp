#ifndef OMEGA_GRAPHICS_ASSET_TEXTURE_PAYLOAD_REGION_HPP
#define OMEGA_GRAPHICS_ASSET_TEXTURE_PAYLOAD_REGION_HPP

#include <omega_graphics/texture/texture_asset.hpp>

#include <span>

namespace omega::asset_detail
{

inline std::span<const std::byte> payload_region(const TextureAsset& asset, size_t region)
{
    return asset.subresources.at(region).data;
}

} // namespace omega::asset_detail

#endif // OMEGA_GRAPHICS_ASSET_TEXTURE_PAYLOAD_REGION_HPP
