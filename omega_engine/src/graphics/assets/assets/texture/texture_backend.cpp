#include <omega/graphics/assets/assets/texture/texture_backend.hpp>
#include <omega/graphics/assets/residency/budget_deferred.hpp>

#include <algorithm>
#include <numeric>
#include <stdexcept>

namespace omega::asset_detail
{

TextureUploadState TextureBackend::begin_upload(const TextureAsset& asset, uint64_t version, uint64_t budget)
{
    const auto meta = describe_texture(asset);
    if (meta.estimated_gpu_bytes > budget)
    {
        throw BudgetDeferred("Texture budget exhausted");
    }

    const bool generate = asset.subresources.size() != uint64_t(asset.mip_levels) * asset.array_layers;
    if (generate && asset.type == ogfx::ImageType::Image3D)
    {
        throw std::invalid_argument("3D texture requires all mips");
    }

    auto result = std::make_shared<GpuTextureRepresentation>();

    ogfx::ImageDesc desc;
    desc.type = asset.type;
    desc.width = asset.width;
    desc.height = asset.height;
    desc.depth = asset.depth;
    desc.mip_levels = asset.mip_levels;
    desc.array_layers = asset.array_layers;
    desc.format = asset.format;
    desc.usage = ogfx::ImageUsage::Sampled | ogfx::ImageUsage::TransferDst | ogfx::ImageUsage::TransferSrc;

    result->image = std::make_unique<ogfx::Image>(m_physical, m_device, desc);
    result->image->allocate_memory();
    result->image->bind_memory();
    result->bytes = result->image->allocation_size();
    if (result->bytes > budget)
        throw BudgetDeferred("Image allocation exceeds budget");

    result->version = version;

    TextureUploadState state;
    state.destination = result;
    state.generate_mipmaps = generate;
    state.subresource_order.resize(asset.subresources.size());

    std::iota(state.subresource_order.begin(), state.subresource_order.end(), size_t(0));
    const auto base_end = std::stable_partition(state.subresource_order.begin(), state.subresource_order.end(), [&asset](size_t index) { return asset.subresources[index].mip_level == 0; });
    state.base_subresource_count = static_cast<size_t>(base_end - state.subresource_order.begin());

    m_representations.push_back(result);

    return state;
}

UploadStep TextureBackend::upload_chunk(const TextureAsset& asset, const TextureUploadState& state, UploadCursor cursor,
                                        GpuUploadManager::Batch& batch, uint64_t byte_budget)
{
    UploadStep result{cursor, 0};

    const auto& destination = state.destination;
    batch.usage.protect(destination);

    auto& cmd = batch.commands;

    ogfx::FormatInfo format;
    if (!ogfx::get_format_info(asset.format, format) || !format.bytes_per_pixel)
        throw std::invalid_argument("Unsupported texture format");

    const uint64_t pixel_bytes = format.bytes_per_pixel;
    const uint64_t alignment = std::lcm(uint64_t(4), pixel_bytes);

    while (result.next.region < state.subresource_order.size())
    {
        const auto& sub = asset.subresources[state.subresource_order[result.next.region]];

        const uint64_t remaining = byte_budget - result.bytes;
        const uint64_t max_pixels = remaining / pixel_bytes;
        if (!max_pixels)
            break;

        const uint32_t width = std::max(1u, asset.width >> sub.mip_level);
        const uint32_t height = std::max(1u, asset.height >> sub.mip_level);
        const uint32_t depth = std::max(1u, asset.depth >> sub.mip_level);

        const uint64_t offset = result.next.offset;
        const uint64_t pixel_index = offset / pixel_bytes;
        const uint64_t slice_pixels = uint64_t(width) * height;
        const uint32_t z = static_cast<uint32_t>(pixel_index / slice_pixels);
        const uint64_t slice_offset = pixel_index % slice_pixels;
        const uint32_t y = static_cast<uint32_t>(slice_offset / width);
        const uint32_t x = static_cast<uint32_t>(slice_offset % width);

        if (z >= depth || offset % pixel_bytes)
            throw std::logic_error("Invalid texture upload cursor");

        uint32_t copy_width = 0;
        uint32_t copy_height = 1;
        if (x == 0 && max_pixels >= width)
        {
            // Upload consecutive complete rows
            copy_width = width;
            copy_height = static_cast<uint32_t>(std::min<uint64_t>(height - y, max_pixels / width));
        }
        else
        {
            // Upload a partial row
            copy_width = static_cast<uint32_t>(std::min<uint64_t>(width - x, max_pixels));
        }

        const uint64_t copy_bytes = uint64_t(copy_width) * copy_height * pixel_bytes;
        if (offset > sub.data.size() || copy_bytes > sub.data.size() - offset)
        {
            throw std::logic_error("Texture chunk exceeds source payload");
        }

        const bool generated_subresource = state.generate_mipmaps && sub.mip_level != 0;

        ogfx::ImageTransitionInfo transition;
        transition.image = destination->image.get();
        transition.base_mip_level = sub.mip_level;
        transition.base_array_layer = sub.array_layer;

        if (offset == 0)
        {
            transition.old_state = generated_subresource ? ogfx::ImageState::ShaderRead : ogfx::ImageState::Undefined;
            transition.new_state = ogfx::ImageState::TransferDst;
            cmd.transition_image(transition);
        }

        const auto source = std::span<const std::byte>(sub.data);
        const auto slice = batch.stage(source.subspan(static_cast<size_t>(offset), static_cast<size_t>(copy_bytes)), alignment);

        ogfx::BufferToImageCopyInfo info;
        info.buffer = slice.buffer;
        info.buffer_offset = slice.offset;
        info.image = destination->image.get();
        info.image_offset_x = static_cast<int32_t>(x);
        info.image_offset_y = static_cast<int32_t>(y);
        info.image_offset_z = static_cast<int32_t>(z);
        info.width = copy_width;
        info.height = copy_height;
        info.depth = 1;
        info.mip_level = sub.mip_level;
        info.base_array_layer = sub.array_layer;
        cmd.copy_buffer_to_image(info);

        result.bytes += copy_bytes;
        result.next.offset += copy_bytes;
        if (result.next.offset == sub.data.size())
        {
            // Generated mip chains need every base
            // subresource to remain in TransferDst
            const bool keep_transfer_dst = state.generate_mipmaps && sub.mip_level == 0;
            if (!keep_transfer_dst)
            {
                transition.old_state = ogfx::ImageState::TransferDst;
                transition.new_state = ogfx::ImageState::ShaderRead;
                cmd.transition_image(transition);
            }

            ++result.next.region;

            result.next.offset = 0;

            // All base mip levels have now been recorded
            if (state.generate_mipmaps && result.next.region == state.base_subresource_count)
            {
                cmd.generate_mipmaps({destination->image.get()});
            }
        }
    }

    result.next.finished = result.next.region == state.subresource_order.size();

    return result;
}

uint64_t TextureBackend::committed_bytes() const
{
    uint64_t bytes = 0;
    for (const auto& weak : m_representations) if (auto rep = weak.lock()) bytes += rep->bytes;
    return bytes;
}

void TextureBackend::trim()
{
    std::erase_if(m_representations, [](const auto& weak){return weak.expired();});
}

} // namespace omega::asset_detail
