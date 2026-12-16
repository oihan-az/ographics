#include <omega/graphics/assets/assets/texture/texture_metadata.hpp>
#include <omega/graphics/assets/core/checked_size.hpp>

#include <algorithm>
#include <stdexcept>
#include <vector>
#include <numeric>

namespace omega
{

using asset_detail::add;
using asset_detail::mul;

TextureMetadata describe_texture(const TextureAsset& asset)
{
    if (!validate_texture_asset(asset))
        throw std::invalid_argument("Invalid texture payload");

    // Sampled color assets only
    switch (asset.format)
    {
    case ogfx::Format::D16_UNORM:
    case ogfx::Format::D24_UNORM_S8_UINT:
    case ogfx::Format::D32_FLOAT:
    case ogfx::Format::D32_FLOAT_S8_UINT:
        throw std::invalid_argument("Depth/stencil is not a sampled color asset");
    default:
        break;
    }

    std::vector<bool> base(asset.array_layers);
    TextureMetadata result{asset.type,  asset.format,     asset.width,       asset.height,
                           asset.depth, asset.mip_levels, asset.array_layers};
    for (const auto& sub : asset.subresources)
    {
        if (!sub.mip_level)
            base[sub.array_layer] = true;

        result.subresources.push_back({sub.mip_level, sub.array_layer, sub.data.size()});

        result.payload_bytes = add(result.payload_bytes, sub.data.size());
    }

    if (!std::all_of(base.begin(), base.end(), [](bool v) { return v; }))
        throw std::invalid_argument("Texture lacks a base mip for an array layer");

    ogfx::FormatInfo format;
    ogfx::get_format_info(asset.format, format);
    for (uint32_t mip = 0; mip < asset.mip_levels; ++mip)
    {
        uint64_t pixels = mul(std::max(1u, asset.width >> mip), std::max(1u, asset.height >> mip));
        pixels = mul(pixels, std::max(1u, asset.depth >> mip));
        result.estimated_gpu_bytes =
            add(result.estimated_gpu_bytes, mul(mul(pixels, asset.array_layers), format.bytes_per_pixel));
    }

    result.upload_order.resize(result.subresources.size());

    std::iota(result.upload_order.begin(), result.upload_order.end(), size_t(0));

    const auto base_end =
        std::stable_partition(result.upload_order.begin(), result.upload_order.end(),
                              [&result](size_t index) { return result.subresources[index].mip_level == 0; });

    result.base_subresource_count = static_cast<size_t>(base_end - result.upload_order.begin());

    return result;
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
