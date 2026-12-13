#ifndef OMEGA_GRAPHICS_ASSET_TEXTURE_SUBRESOURCE_METADATA_HPP
#define OMEGA_GRAPHICS_ASSET_TEXTURE_SUBRESOURCE_METADATA_HPP

#include <cstdint>

namespace omega
{

struct TextureSubresourceMetadata
{
    uint32_t mip_level = 0;

    uint32_t array_layer = 0;

    uint64_t bytes = 0;

    bool operator==(const TextureSubresourceMetadata&) const = default;
};

} // namespace omega

#endif #define OMEGA_GRAPHICS_ASSET_TEXTURE_SUBRESOURCE_METADATA_HPP
