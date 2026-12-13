#include <omega/graphics/assets/assets/texture/texture_backend.hpp>
#include <omega/graphics/assets/residency/budget_deferred.hpp>

#include <algorithm>
#include <numeric>
#include <stdexcept>

namespace omega::asset_detail
{
std::shared_ptr<GpuTextureRepresentation> TextureBackend::upload(const TextureAsset& asset, uint64_t version, GpuUploadManager::Batch& batch, uint64_t budget)
{
    const auto meta = describe_texture(asset);
    if (meta.estimated_gpu_bytes > budget) 
        throw BudgetDeferred("Texture budget exhausted");

    const bool generate = asset.subresources.size() != uint64_t(asset.mip_levels) * asset.array_layers;
    if (generate && asset.type == ogfx::ImageType::Image3D)
        throw std::invalid_argument("3D texture requires all mips; RHI mip generation is 2D only");

    auto result = std::make_shared<GpuTextureRepresentation>();
    ogfx::ImageDesc desc;
    desc.type = asset.type; desc.width = asset.width; desc.height = asset.height; desc.depth = asset.depth;
    desc.mip_levels = asset.mip_levels; desc.array_layers = asset.array_layers; desc.format = asset.format;
    desc.usage = ogfx::ImageUsage::Sampled | ogfx::ImageUsage::TransferDst | ogfx::ImageUsage::TransferSrc;
    result->image = std::make_unique<ogfx::Image>(m_physical, m_device, desc);
    result->image->allocate_memory();
    result->image->bind_memory();
    result->bytes = result->image->allocation_size();
    if (result->bytes > budget) 
        throw BudgetDeferred("Image allocation exceeds budget");
    result->version = version;
    m_representations.push_back(result);

    batch.usage.protect(result);
    auto& cmd = batch.commands;
    ogfx::ImageTransitionInfo transition;
    transition.image = result->image.get();
    transition.old_state = ogfx::ImageState::Undefined;
    transition.new_state = ogfx::ImageState::TransferDst;
    transition.mip_level_count = generate ? 1 : asset.mip_levels;
    transition.array_layer_count = asset.array_layers;
    cmd.transition_image(transition);

    ogfx::FormatInfo format;
    ogfx::get_format_info(asset.format, format);
    auto copy = [&](const TextureSubresource& sub)
    {
        const auto slice = batch.stage(sub.data, std::lcm(uint64_t(4), uint64_t(format.bytes_per_pixel)));
        ogfx::BufferToImageCopyInfo info;
        info.buffer = slice.buffer; info.buffer_offset = slice.offset; info.image = result->image.get();
        info.width = std::max(1u, asset.width >> sub.mip_level);
        info.height = std::max(1u, asset.height >> sub.mip_level);
        info.depth = std::max(1u, asset.depth >> sub.mip_level);
        info.mip_level = sub.mip_level; info.base_array_layer = sub.array_layer;
        cmd.copy_buffer_to_image(info);
    };

    for (const auto& sub : asset.subresources)
    {
        if (!generate || sub.mip_level == 0)
            copy(sub);
    }

    if (generate)
    {
        // RHI helper expects mip 0 in TransferDst, higher mips Undefined
        cmd.generate_mipmaps({result->image.get()});
        for (const auto& sub : asset.subresources)
        {
            if (!sub.mip_level) 
                continue;

            ogfx::ImageTransitionInfo single;
            single.image = result->image.get(); single.base_mip_level = sub.mip_level;
            single.base_array_layer = sub.array_layer;
            single.old_state = ogfx::ImageState::ShaderRead; single.new_state = ogfx::ImageState::TransferDst;
            cmd.transition_image(single);
            copy(sub);
            std::swap(single.old_state, single.new_state);
            cmd.transition_image(single);
        }
    }
    else
    {
        transition.old_state = ogfx::ImageState::TransferDst;
        transition.new_state = ogfx::ImageState::ShaderRead;
        cmd.transition_image(transition);
    }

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
