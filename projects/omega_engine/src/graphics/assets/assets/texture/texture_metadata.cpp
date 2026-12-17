#include <omega/graphics/assets/assets/texture/texture_metadata.hpp>
#include <omega/graphics/assets/core/checked_size.hpp>

#include <algorithm>
#include <stdexcept>
#include <vector>
#include <unordered_set>
#include <utility>
#include <numeric>

namespace omega
{

using asset_detail::add;
using asset_detail::mul;

TextureMetadata describe_texture(const TextureAsset& asset)
{
    if (!validate_texture_asset(asset))
        throw std::invalid_argument("Invalid texture payload");

    TextureMetadata result{asset.type,  asset.format,     asset.width,       asset.height,
                           asset.depth, asset.mip_levels, asset.array_layers};
    for (const auto& sub : asset.subresources)
        result.subresources.push_back({sub.mip_level, sub.array_layer, sub.data.size()});

    return describe_texture(std::move(result));
}

TextureMetadata describe_texture(TextureMetadata metadata)
{
    if (!metadata.width || !metadata.height || !metadata.depth || !metadata.mip_levels || !metadata.array_layers)
        throw std::invalid_argument("Invalid texture dimensions");

    ogfx::FormatInfo format{};
    if (!ogfx::get_format_info(metadata.format, format) || !format.bytes_per_pixel)
        throw std::invalid_argument("Invalid texture format");

    switch (metadata.format)
    {
    case ogfx::Format::D16_UNORM:
    case ogfx::Format::D24_UNORM_S8_UINT:
    case ogfx::Format::D32_FLOAT:
    case ogfx::Format::D32_FLOAT_S8_UINT:
        throw std::invalid_argument("Depth/stencil is not a sampled color asset");
    default:
        break;
    }

    switch (metadata.type)
    {
    case ogfx::ImageType::Image1D:
        if (metadata.height != 1 || metadata.depth != 1)
            throw std::invalid_argument("Invalid 1D texture dimensions");
        break;
    case ogfx::ImageType::Image2D:
        if (metadata.depth != 1)
            throw std::invalid_argument("Invalid 2D texture dimensions");
        break;
    case ogfx::ImageType::Image3D:
        if (metadata.array_layers != 1)
            throw std::invalid_argument("Invalid 3D texture layers");
        break;
    case ogfx::ImageType::Cube:
        if (metadata.depth != 1 || metadata.width != metadata.height || metadata.array_layers % 6)
            throw std::invalid_argument("Invalid cube texture dimensions");
        break;
    default:
        throw std::invalid_argument("Invalid texture type");
    }

    uint32_t maximum = std::max({metadata.width, metadata.height, metadata.depth});
    uint32_t levels = 1;
    while (maximum > 1)
    {
        maximum >>= 1;
        ++levels;
    }
    if (metadata.mip_levels > levels)
        throw std::invalid_argument("Invalid texture mip count");

    using asset_detail::add;
    using asset_detail::mul;
    const auto mip_bytes = [&](uint32_t mip)
    {
        uint64_t pixels = mul(std::max(1u, metadata.width >> mip), std::max(1u, metadata.height >> mip));
        return mul(mul(pixels, std::max(1u, metadata.depth >> mip)), format.bytes_per_pixel);
    };

    metadata.payload_bytes = 0;
    metadata.estimated_gpu_bytes = 0;

    std::unordered_set<uint64_t> seen;
    size_t base_count = 0;
    for (const auto& sub : metadata.subresources)
    {
        if (sub.mip_level >= metadata.mip_levels || sub.array_layer >= metadata.array_layers ||
            sub.bytes != mip_bytes(sub.mip_level) ||
            !seen.insert(uint64_t(sub.mip_level) * metadata.array_layers + sub.array_layer).second)
            throw std::invalid_argument("Invalid texture subresource");
        if (sub.mip_level == 0)
            ++base_count;
        metadata.payload_bytes = add(metadata.payload_bytes, sub.bytes);
    }
    if (base_count != metadata.array_layers)
        throw std::invalid_argument("Texture is missing base mips");

    for (uint32_t mip = 0; mip < metadata.mip_levels; ++mip)
        metadata.estimated_gpu_bytes = add(metadata.estimated_gpu_bytes, mul(mip_bytes(mip), metadata.array_layers));

    metadata.upload_order.resize(metadata.subresources.size());
    std::iota(metadata.upload_order.begin(), metadata.upload_order.end(), size_t{0});
    std::stable_partition(metadata.upload_order.begin(), metadata.upload_order.end(),
                          [&](size_t index) { return metadata.subresources[index].mip_level == 0; });
    metadata.base_subresource_count = base_count;
    return metadata;
}

bool same_metadata(const TextureMetadata& a, const TextureMetadata& b)
{
    return a.type == b.type && a.format == b.format && a.width == b.width && a.height == b.height &&
           a.depth == b.depth && a.mip_levels == b.mip_levels && a.array_layers == b.array_layers &&
           a.payload_bytes == b.payload_bytes && a.subresources == b.subresources;
}

TextureViewDesc full_texture_view(const TextureMetadata& meta)
{
    TextureViewDesc desc;
    desc.mip_level_count = meta.mip_levels;
    desc.array_layer_count = meta.array_layers;
    switch (meta.type)
    {
    case ogfx::ImageType::Image1D:
        desc.type = meta.array_layers == 1 ? ogfx::ImageViewType::View1D : ogfx::ImageViewType::View1DArray;
        break;
    case ogfx::ImageType::Image2D:
        desc.type = meta.array_layers == 1 ? ogfx::ImageViewType::View2D : ogfx::ImageViewType::View2DArray;
        break;
    case ogfx::ImageType::Image3D:
        desc.type = ogfx::ImageViewType::View3D;
        break;
    case ogfx::ImageType::Cube:
        desc.type = meta.array_layers == 6 ? ogfx::ImageViewType::Cube : ogfx::ImageViewType::CubeArray;
        break;
    default:
        throw std::invalid_argument("Invalid texture type");
    }
    return desc;
}

} // namespace omega
