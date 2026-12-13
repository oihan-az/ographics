#ifndef OMEGA_GRAPHICS_ASSET_TEXTURE_METADATA_HPP
#define OMEGA_GRAPHICS_ASSET_TEXTURE_METADATA_HPP

#include <omega/texture/texture_asset.hpp>
#include <omega/texture/texture_view_desc.hpp>
#include <cstdint>

namespace omega
{

struct TextureMetadata
{
    ogfx::ImageType type;
    ogfx::Format format;
    uint32_t width, height, depth, mip_levels, array_layers;
    uint64_t payload_bytes = 0;
    uint64_t estimated_gpu_bytes = 0;
};

TextureMetadata describe_texture(const TextureAsset&);
bool same_metadata(const TextureMetadata&, const TextureMetadata&);
TextureViewDesc full_texture_view(const TextureMetadata&);

} // namespace omega

#endif OMEGA_GRAPHICS_ASSET_TEXTURE_METADATA_HPP
