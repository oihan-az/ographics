#ifndef OMEGA_GRAPHICS_ASSET_TEXTURE_METADATA_HPP
#define OMEGA_GRAPHICS_ASSET_TEXTURE_METADATA_HPP

#include <omega_graphics/texture/texture_asset.hpp>
#include <omega_graphics/texture/texture_view_desc.hpp>
#include <omega_graphics/assets/assets/texture/texture_subresource_metadata.hpp>

#include <cstdint>
#include <vector>

namespace omega
{

struct TextureMetadata
{
    ogfx::ImageType type;
    ogfx::Format format;
    uint32_t width, height, depth, mip_levels, array_layers;
    uint64_t payload_bytes = 0;
    uint64_t estimated_gpu_bytes = 0;

    std::vector<TextureSubresourceMetadata> subresources;
    std::vector<size_t> upload_order;
    size_t base_subresource_count = 0;

    bool requires_mip_generation() const { return subresources.size() != uint64_t(mip_levels) * array_layers; }

    uint64_t region_size(size_t region) const { return subresources.at(region).bytes; }

    size_t region_count() const { return subresources.size(); }
};

TextureMetadata describe_texture(const TextureAsset&);
// Compute derived streaming metadata and validate a payload-free description
TextureMetadata describe_texture(TextureMetadata);
bool same_metadata(const TextureMetadata&, const TextureMetadata&);
TextureViewDesc full_texture_view(const TextureMetadata&);

} // namespace omega

#endif // OMEGA_GRAPHICS_ASSET_TEXTURE_METADATA_HPP
