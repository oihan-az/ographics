#include <omega_editor/assets/texture_thumbnail_cache.hpp>
#include <omega_editor/assets/texture_preview_format.hpp>
#include <omega_editor/ui/imgui_layer.hpp>

#include <omega/graphics/graphics_system.hpp>
#include <omega/texture/texture_system.hpp>

#include <ogfx/buffer.hpp>
#include <ogfx/command_buffer.hpp>
#include <ogfx/image.hpp>
#include <ogfx/image_view.hpp>

#include <algorithm>
#include <cassert>
#include <cstring>

namespace omega_editor
{

TextureThumbnailCache::TextureThumbnailCache(omega::GraphicsSystem& graphics, ImGuiLayer& imgui)
    : m_graphics(graphics), m_imgui(imgui), m_cache(graphics.max_frames_in_flight(), max_thumbnails, max_unused_frames)
{
    m_frames.resize(graphics.max_frames_in_flight());

    for (FrameResources& frame : m_frames)
        frame.staging_buffers.reserve(max_uploads_per_frame);
}

TextureThumbnailCache::~TextureThumbnailCache()
{
    clear();
}

void TextureThumbnailCache::begin_frame(uint32_t frame_index)
{
    assert(frame_index < m_frames.size());

    // The engine has already waited for this frame slot
    m_frames[frame_index].staging_buffers.clear();

    m_cache.begin_frame(frame_index);
}

std::optional<ImTextureID> TextureThumbnailCache::get_thumbnail(omega::TextureHandle texture, uint32_t array_layer)
{
    const auto* data = m_graphics.textures().get(texture);

    if (!data || array_layer >= data->asset.array_layers)
        return std::nullopt;

    return m_cache.get_thumbnail({texture, array_layer});
}

bool TextureThumbnailCache::generate_thumbnail(const omega::TextureAsset& asset, uint32_t array_layer, ThumbnailData& thumbnail) const
{
    if (asset.depth != 1 || asset.width == 0 || asset.height == 0 || array_layer >= asset.array_layers)
        return false;

    const PreviewFormat format = get_preview_format(asset.format);

    if (!format.is_valid())
        return false;

    ogfx::FormatInfo format_info{};

    if (!ogfx::get_format_info(asset.format, format_info))
        return false;

    const uint32_t pixel_size = format_info.bytes_per_pixel;
    if (pixel_size != format.pixel_size())
        return false;

    // Calculate thumbnail dimensions
    const uint32_t longest_dimension = std::max(asset.width, asset.height);
    const double scale = std::min(1.0, double(thumbnail_resolution) / double(longest_dimension));
    thumbnail.width = std::max(1u, static_cast<uint32_t>(asset.width * scale));
    thumbnail.height = std::max(1u, static_cast<uint32_t>(asset.height * scale));
    const uint32_t target_dimension = std::max(thumbnail.width, thumbnail.height);

    // Select the appropriate mip from the requested array layer
    const omega::TextureSubresource* source = nullptr;

    uint32_t source_width = 0;
    uint32_t source_height = 0;

    for (const omega::TextureSubresource& subresource : asset.subresources)
    {
        if (subresource.array_layer != array_layer || subresource.mip_level >= asset.mip_levels ||
            subresource.mip_level >= 32)
            continue;

        const uint32_t width = std::max(1u, asset.width >> subresource.mip_level);
        const uint32_t height = std::max(1u, asset.height >> subresource.mip_level);

        if (std::max(width, height) < target_dimension)
            continue;

        // Validate tightly packed source pixel data
        if (subresource.data.size() / pixel_size / height < width)
            continue;

        if (!source || subresource.mip_level > source->mip_level)
        {
            source = &subresource;

            source_width = width;
            source_height = height;
        }
    }

    if (!source)
        return false;

    thumbnail.pixels.resize(static_cast<size_t>(thumbnail.width) * thumbnail.height * 4);

    // Resample and convert to RGBA8
    for (uint32_t y = 0; y < thumbnail.height; ++y)
    {
        for (uint32_t x = 0; x < thumbnail.width; ++x)
        {
            const uint32_t source_x = std::min(source_width - 1, static_cast<uint32_t>((x + 0.5) * source_width / thumbnail.width));
            const uint32_t source_y = std::min(source_height - 1, static_cast<uint32_t>((y + 0.5) * source_height / thumbnail.height));

            const size_t source_offset = (static_cast<size_t>(source_y) * source_width + source_x) * pixel_size;
            const size_t destination_offset = (static_cast<size_t>(y) * thumbnail.width + x) * 4;

            const PreviewPixel pixel = decode_preview_pixel(source->data.data() + source_offset, format);
            std::memcpy(thumbnail.pixels.data() + destination_offset, pixel.data(), pixel.size());
        }
    }

    return true;
}

bool TextureThumbnailCache::upload_thumbnail(ogfx::CommandBuffer& cmd, uint32_t frame_index,
                                             const ThumbnailData& thumbnail, const ThumbnailKey& key)
{
    // Create thumbnail image
    ThumbnailImageDesc image_desc{};
    image_desc.width = thumbnail.width;
    image_desc.height = thumbnail.height;
    image_desc.format = ogfx::Format::RGBA8_UNORM;

    auto image = create_thumbnail_image(m_graphics, m_imgui, image_desc);

    if (!image)
        return false;

    // Create staging buffer
    ogfx::BufferDesc staging_desc{};
    staging_desc.size = thumbnail.pixels.size();
    staging_desc.usage = ogfx::BufferUsage::TransferSrc;
    staging_desc.memory_properties = ogfx::MemoryProperty::HostVisible | ogfx::MemoryProperty::HostCoherent;

    auto staging = std::make_unique<ogfx::Buffer>(m_graphics.physical_device(), m_graphics.device(), staging_desc);

    staging->allocate_memory();
    staging->bind_memory();

    ogfx::BufferWriteInfo write_info{};
    write_info.data = thumbnail.pixels.data();
    write_info.size = thumbnail.pixels.size();

    staging->write(write_info);

    ogfx::Image* destination = image->image.get();

    // Transfer ownership before recording GPU commands
    // The upload itself counts as an in-flight use
    if (!m_cache.publish(key, image, true))
        return false;

    FrameResources& frame = m_frames[frame_index];

    frame.staging_buffers.push_back(std::move(staging));

    // Undefined to TransferDst
    ogfx::ImageTransitionInfo transition{};
    transition.image = destination;
    transition.aspect = ogfx::ImageAspect::Color;
    transition.old_state = ogfx::ImageState::Undefined;
    transition.new_state = ogfx::ImageState::TransferDst;
    transition.base_mip_level = 0;
    transition.mip_level_count = 1;
    transition.base_array_layer = 0;
    transition.array_layer_count = 1;

    cmd.transition_image(transition);

    // Upload pixels
    ogfx::BufferToImageCopyInfo copy_info{};
    copy_info.buffer = frame.staging_buffers.back().get();
    copy_info.buffer_offset = 0;
    copy_info.image = destination;
    copy_info.aspect = ogfx::ImageAspect::Color;
    copy_info.width = thumbnail.width;
    copy_info.height = thumbnail.height;
    copy_info.depth = 1;
    copy_info.mip_level = 0;
    copy_info.base_array_layer = 0;
    copy_info.array_layer_count = 1;

    cmd.copy_buffer_to_image(copy_info);

    // TransferDst to ShaderRead
    transition.old_state = ogfx::ImageState::TransferDst;
    transition.new_state = ogfx::ImageState::ShaderRead;

    cmd.transition_image(transition);

    return true;
}

void TextureThumbnailCache::record_uploads(ogfx::CommandBuffer& cmd, uint32_t frame_index)
{
    assert(frame_index < m_frames.size());

    m_cache.collect_unused(
        [this](const ThumbnailKey& key)
        {
            const auto* data = m_graphics.textures().get(key.texture);

            return data && key.array_layer < data->asset.array_layers;
        });

    const auto requests = m_cache.pending_requests();

    uint32_t uploads = 0;

    for (const ThumbnailKey& key : requests)
    {
        if (uploads >= max_uploads_per_frame)
            break;

        const auto* data = m_graphics.textures().get(key.texture);

        if (!data)
            continue;

        ThumbnailData thumbnail;

        if (!generate_thumbnail(data->asset, key.array_layer, thumbnail))
        {
            m_cache.mark_unsupported(key);
            continue;
        }

        if (!m_cache.make_room(key))
            break;

        if (upload_thumbnail(cmd, frame_index, thumbnail, key))
            ++uploads;
    }
}

void TextureThumbnailCache::clear()
{
    m_cache.clear();

    m_frames.clear();
}

} // namespace omega_editor