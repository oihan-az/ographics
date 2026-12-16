#include <omega/graphics/assets/assets/texture/texture_backend.hpp>
#include <omega/graphics/assets/residency/budget_deferred.hpp>

#include <algorithm>
#include <numeric>
#include <stdexcept>

namespace omega::asset_detail
{

namespace
{

struct TextureCopyRegion
{
    uint32_t x = 0;
    uint32_t y = 0;
    uint32_t z = 0;

    uint32_t width = 0;
    uint32_t height = 1;

    uint64_t bytes = 0;
};

uint64_t pixel_size(ogfx::Format format)
{
    ogfx::FormatInfo info{};

    if (!ogfx::get_format_info(format, info) || !info.bytes_per_pixel)
    {
        throw std::invalid_argument("Unsupported texture format");
    }

    return info.bytes_per_pixel;
}

TextureCopyRegion select_region(const TextureMetadata& meta, const TextureSubresourceMetadata& sub, uint64_t offset,
                                uint64_t budget)
{
    const uint64_t pixel_bytes = pixel_size(meta.format);
    const uint32_t width = std::max(1u, meta.width >> sub.mip_level);
    const uint32_t height = std::max(1u, meta.height >> sub.mip_level);
    const uint32_t depth = std::max(1u, meta.depth >> sub.mip_level);

    if (offset >= sub.bytes || offset % pixel_bytes)
        throw std::logic_error("Invalid texture upload offset");

    const uint64_t max_pixels = std::min(budget, sub.bytes - offset) / pixel_bytes;
    if (!max_pixels)
        return {};

    const uint64_t index = offset / pixel_bytes;
    const uint64_t slice_pixels = uint64_t(width) * height;

    TextureCopyRegion region;
    region.z = static_cast<uint32_t>(index / slice_pixels);
    region.y = static_cast<uint32_t>((index % slice_pixels) / width);
    region.x = static_cast<uint32_t>(index % width);

    if (region.z >= depth)
        throw std::logic_error("Texture upload exceeds image depth");

    if (region.x == 0 && max_pixels >= width)
    {
        region.width = width;
        region.height = static_cast<uint32_t>(std::min<uint64_t>(height - region.y, max_pixels / width));
    }
    else
    {
        region.width = static_cast<uint32_t>(std::min<uint64_t>(width - region.x, max_pixels));
    }

    region.bytes = uint64_t(region.width) * region.height * pixel_bytes;

    return region;
}

} // namespace

TextureUploadState TextureBackend::begin_upload(const TextureMetadata& meta, uint64_t version, uint64_t budget)
{
    if (meta.estimated_gpu_bytes > budget)
        throw BudgetDeferred("Texture budget exhausted");

    if (meta.requires_mip_generation() && meta.type == ogfx::ImageType::Image3D)
        throw std::invalid_argument("3D texture requires all mips");

    auto result = std::make_shared<GpuTextureRepresentation>();

    ogfx::ImageDesc desc;
    desc.type = meta.type;
    desc.width = meta.width;
    desc.height = meta.height;
    desc.depth = meta.depth;
    desc.mip_levels = meta.mip_levels;
    desc.array_layers = meta.array_layers;
    desc.format = meta.format;
    desc.usage = ogfx::ImageUsage::Sampled | ogfx::ImageUsage::TransferDst | ogfx::ImageUsage::TransferSrc;

    result->image = std::make_unique<ogfx::Image>(m_physical, m_device, desc);
    result->image->allocate_memory();
    result->image->bind_memory();
    result->bytes = result->image->allocation_size();
    if (result->bytes > budget)
        throw BudgetDeferred("Image allocation exceeds budget");

    result->version = version;

    m_representations.push_back(result);

    return {std::move(result), {}};
}

UploadChunk TextureBackend::plan_chunk(const TextureMetadata& meta, UploadCursor cursor, uint64_t byte_budget)
{
    if (cursor.finished)
        return {};

    const size_t source_region = meta.upload_order.at(cursor.region);
    const auto& sub = meta.subresources.at(source_region);
    const auto region = select_region(meta, sub, cursor.offset, byte_budget);
    if (!region.bytes)
        return {};

    UploadChunk chunk;
    chunk.begin = cursor;
    chunk.source_region = source_region;
    chunk.source_offset = cursor.offset;
    chunk.source_bytes = region.bytes;
    chunk.transfer_bytes = region.bytes;

    cursor.offset += region.bytes;
    if (cursor.offset == sub.bytes)
    {
        ++cursor.region;

        cursor.offset = 0;
    }

    cursor.finished = cursor.region == meta.upload_order.size();

    chunk.next = cursor;

    return chunk;
}

void TextureBackend::record_chunk(const TextureMetadata& meta, const TextureUploadState& state,
                                  const UploadChunk& chunk, std::span<const std::byte> bytes,
                                  GpuUploadManager::Batch& batch)
{
    if (bytes.size() != chunk.source_bytes)
    {
        throw std::invalid_argument("Incorrect texture chunk size");
    }

    const auto& sub = meta.subresources.at(chunk.source_region);
    const auto region = select_region(meta, sub, chunk.source_offset, chunk.source_bytes);
    if (region.bytes != bytes.size())
    {
        throw std::logic_error("Invalid texture copy region");
    }

    const auto& destination = state.destination;

    batch.usage.protect(destination);

    auto& cmd = batch.commands;

    const bool generate = meta.requires_mip_generation();

    ogfx::ImageTransitionInfo transition;
    transition.image = destination->image.get();
    transition.base_mip_level = sub.mip_level;
    transition.base_array_layer = sub.array_layer;

    if (chunk.source_offset == 0)
    {
        transition.old_state =
            generate && sub.mip_level != 0 ? ogfx::ImageState::ShaderRead : ogfx::ImageState::Undefined;
        transition.new_state = ogfx::ImageState::TransferDst;

        cmd.transition_image(transition);
    }

    const auto slice = batch.stage(bytes, std::lcm(uint64_t(4), pixel_size(meta.format)));

    ogfx::BufferToImageCopyInfo info;

    info.buffer = slice.buffer;
    info.buffer_offset = slice.offset;
    info.image = destination->image.get();
    info.image_offset_x = static_cast<int32_t>(region.x);
    info.image_offset_y = static_cast<int32_t>(region.y);
    info.image_offset_z = static_cast<int32_t>(region.z);
    info.width = region.width;
    info.height = region.height;
    info.depth = 1;
    info.mip_level = sub.mip_level;
    info.base_array_layer = sub.array_layer;

    cmd.copy_buffer_to_image(info);

    const bool subresource_finished = chunk.source_offset + chunk.source_bytes == sub.bytes;
    if (!subresource_finished)
        return;

    if (!generate || sub.mip_level != 0)
    {
        transition.old_state = ogfx::ImageState::TransferDst;
        transition.new_state = ogfx::ImageState::ShaderRead;

        cmd.transition_image(transition);
    }

    if (generate && chunk.next.region == meta.base_subresource_count)
        cmd.generate_mipmaps({destination->image.get()});
}

uint64_t TextureBackend::committed_bytes() const
{
    uint64_t bytes = 0;
    for (const auto& weak : m_representations)
        if (auto rep = weak.lock())
            bytes += rep->bytes;
    return bytes;
}

void TextureBackend::trim()
{
    std::erase_if(m_representations, [](const auto& weak) { return weak.expired(); });
}

} // namespace omega::asset_detail
