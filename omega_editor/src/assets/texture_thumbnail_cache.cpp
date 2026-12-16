#include <omega_editor/assets/texture_thumbnail_cache.hpp>
#include <omega_editor/assets/texture_preview_format.hpp>
#include <omega_editor/ui/imgui_layer.hpp>
#include <omega_editor/rendering/asset_consumer.hpp>

#include <omega/graphics/graphics_system.hpp>

#include <ogfx/buffer.hpp>
#include <ogfx/command_buffer.hpp>
#include <ogfx/image.hpp>
#include <ogfx/image_view.hpp>

#include <algorithm>
#include <cassert>
#include <cstring>
#include <span>
#include <utility>

namespace omega_editor
{

TextureThumbnailCache::TextureThumbnailCache(omega::GraphicsSystem& graphics, ImGuiLayer& imgui)
    : m_graphics(graphics), m_imgui(imgui), m_cache(graphics.max_frames_in_flight(), max_thumbnails, max_unused_frames)
{
    m_pending.reserve(max_uploads_per_frame);
}

TextureThumbnailCache::~TextureThumbnailCache()
{
    clear();
}

void TextureThumbnailCache::begin_frame(uint32_t frame_index)
{
    m_cache.begin_frame(frame_index);

    m_graphics.submissions().poll();
    std::erase_if(m_pending,
                  [this](PendingThumbnail& pending)
                  {
                      if (!pending.submission.complete())
                          return false;
                      const auto* info = m_graphics.assets().inspect(pending.key.texture);
                      if (info && info->revision == pending.revision)
                          m_cache.publish(pending.key, pending.image, false, pending.revision);
                      return true;
                  });

    auto& assets = m_graphics.assets();
    m_cache.collect_unused(
        [&](const ThumbnailKey& key)
        {
            const auto* metadata = assets.metadata(key.texture);
            return metadata && key.array_layer < metadata->array_layers;
        });
}

std::optional<ImTextureID> TextureThumbnailCache::get_thumbnail(omega::TextureHandle texture, uint32_t array_layer)
{
    const auto* data = m_graphics.assets().metadata(texture);
    if (!data || array_layer >= data->array_layers)
        return std::nullopt;

    return m_cache.get_thumbnail({texture, array_layer}, m_graphics.assets().inspect(texture)->revision);
}

bool TextureThumbnailCache::generate_thumbnail(const omega::TextureAsset& asset, uint32_t array_layer,
                                               ThumbnailData& thumbnail) const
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
            const uint32_t source_x =
                std::min(source_width - 1, static_cast<uint32_t>((x + 0.5) * source_width / thumbnail.width));
            const uint32_t source_y =
                std::min(source_height - 1, static_cast<uint32_t>((y + 0.5) * source_height / thumbnail.height));

            const size_t source_offset = (static_cast<size_t>(source_y) * source_width + source_x) * pixel_size;
            const size_t destination_offset = (static_cast<size_t>(y) * thumbnail.width + x) * 4;

            const PreviewPixel pixel = decode_preview_pixel(source->data.data() + source_offset, format);
            std::memcpy(thumbnail.pixels.data() + destination_offset, pixel.data(), pixel.size());
        }
    }

    return true;
}

bool TextureThumbnailCache::upload_thumbnail(const ThumbnailData& thumbnail, const ThumbnailKey& key, uint64_t revision)
{
    auto& uploads = m_graphics.assets().uploads();
    auto* batch = uploads.begin();
    if (!batch)
        return false;

    try
    {
        auto image =
            create_thumbnail_image(m_graphics, m_imgui, {thumbnail.width, thumbnail.height, ogfx::Format::RGBA8_UNORM});
        if (!image)
        {
            uploads.cancel();
            return false;
        }
        auto source = batch->stage(std::as_bytes(std::span(thumbnail.pixels)), 4);
        ogfx::ImageTransitionInfo transition{};
        transition.image = image->image.get();
        transition.aspect = ogfx::ImageAspect::Color;
        transition.old_state = ogfx::ImageState::Undefined;
        transition.new_state = ogfx::ImageState::TransferDst;
        transition.mip_level_count = 1;
        transition.array_layer_count = 1;
        batch->commands.transition_image(transition);

        ogfx::BufferToImageCopyInfo copy{};
        copy.buffer = source.buffer;
        copy.buffer_offset = source.offset;
        copy.image = image->image.get();
        copy.aspect = ogfx::ImageAspect::Color;
        copy.width = thumbnail.width;
        copy.height = thumbnail.height;
        copy.depth = 1;
        copy.array_layer_count = 1;
        batch->commands.copy_buffer_to_image(copy);

        transition.old_state = ogfx::ImageState::TransferDst;
        transition.new_state = ogfx::ImageState::ShaderRead;
        batch->commands.transition_image(transition);

        // Establish ownership before submitting. No allocating operation
        // may follow successful submission before recording its token
        m_pending.push_back({key, revision, std::move(image), {}});
        try
        {
            m_pending.back().submission = uploads.submit();
        }
        catch (...)
        {
            uploads.cancel();
            m_pending.pop_back();
            throw;
        }
        return true;
    }
    catch (const omega::StagingBudgetDeferred&)
    {
        uploads.cancel();
        return false;
    }
    catch (...)
    {
        uploads.cancel();
        throw;
    }
}

void TextureThumbnailCache::request_payloads()
{
    // Only outstanding thumbnail jobs require CPU pixels
    auto& assets = m_graphics.assets();
    for (const auto& key : m_cache.pending_requests())
    {
        if (std::any_of(m_pending.begin(), m_pending.end(), [&](const auto& p) { return p.key == key; }))
            continue;
        assets.acquire_cpu(key.texture, {omega::AssetPriority::Background, false}, typeid(AssetConsumer));
    }
}

void TextureThumbnailCache::update()
{
    auto& assets = m_graphics.assets();

    uint32_t count = 0;
    for (const ThumbnailKey& key : m_cache.pending_requests())
    {
        if (count >= max_uploads_per_frame || m_pending.size() >= max_uploads_per_frame)
            break;
        if (std::any_of(m_pending.begin(), m_pending.end(), [&](const auto& pending) { return pending.key == key; }))
            continue;

        const auto* info = assets.inspect(key.texture);
        if (!info)
            continue;

        const uint64_t revision = info->revision;
        auto payload =
            assets.acquire_cpu(key.texture, {omega::AssetPriority::Background, false}, typeid(AssetConsumer));
        if (!payload)
            continue;

        ThumbnailData thumbnail;
        if (!generate_thumbnail(*payload.payload, key.array_layer, thumbnail))
        {
            m_cache.mark_unsupported(key);
            continue;
        }

        if (!upload_thumbnail(thumbnail, key, revision))
            break;
        ++count;
    }
}

void TextureThumbnailCache::clear()
{
    for (const auto& pending : m_pending)
        m_graphics.submissions().wait(pending.submission);
    m_pending.clear();
    m_cache.clear();
}

} // namespace omega_editor
