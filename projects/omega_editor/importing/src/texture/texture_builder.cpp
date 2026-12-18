#include <omega_importing/texture/texture_builder.hpp>

#include <algorithm>
#include <bit>
#include <limits>
#include <stdexcept>
#include <utility>

namespace omega::importing
{

TextureAsset make_texture_2d(uint32_t width, uint32_t height, ogfx::Format format, std::vector<std::byte> data)
{
    ogfx::FormatInfo info{};
    const auto pixel_count = static_cast<uint64_t>(width) * height;
    if (!width || !height || !ogfx::get_format_info(format, info) || !info.bytes_per_pixel ||
        pixel_count > std::numeric_limits<size_t>::max() / info.bytes_per_pixel ||
        data.size() != pixel_count * info.bytes_per_pixel)
        throw std::invalid_argument("Invalid decoded texture data");

    TextureAsset result;
    result.type = ogfx::ImageType::Image2D;
    result.format = format;
    result.width = width;
    result.height = height;
    result.depth = 1;
    result.mip_levels = std::bit_width(std::max(width, height));
    result.array_layers = 1;
    result.subresources.push_back({.mip_level = 0, .array_layer = 0, .data = std::move(data)});
    return result;
}

} // namespace omega::importing
