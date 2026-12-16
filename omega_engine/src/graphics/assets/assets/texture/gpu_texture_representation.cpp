#include <omega/graphics/assets/assets/texture/gpu_texture_representation.hpp>

namespace omega
{
const GpuTextureView* GpuTextureRepresentation::get_view(const TextureMetadata& meta, const TextureViewDesc& desc)
{
    if (desc.aspect != ogfx::ImageAspect::Color || !desc.mip_level_count || !desc.array_layer_count ||
        desc.base_mip_level >= meta.mip_levels || desc.mip_level_count > meta.mip_levels - desc.base_mip_level ||
        desc.base_array_layer >= meta.array_layers ||
        desc.array_layer_count > meta.array_layers - desc.base_array_layer)
        return nullptr;

    const auto type = desc.type;
    const auto layers = desc.array_layer_count;
    bool compatible = false;
    switch (meta.type)
    {
    case ogfx::ImageType::Image1D:
        compatible = (type == ogfx::ImageViewType::View1D && layers == 1) || type == ogfx::ImageViewType::View1DArray;
        break;
    case ogfx::ImageType::Image2D:
    case ogfx::ImageType::Cube:
        compatible = (type == ogfx::ImageViewType::View2D && layers == 1) || type == ogfx::ImageViewType::View2DArray;
        if (meta.type == ogfx::ImageType::Cube)
            compatible |= (type == ogfx::ImageViewType::Cube && layers == 6) ||
                          (type == ogfx::ImageViewType::CubeArray && layers % 6 == 0);
        break;
    case ogfx::ImageType::Image3D:
        compatible = type == ogfx::ImageViewType::View3D && layers == 1;
        break;
    default:
        break;
    }

    if (!compatible)
        return nullptr;

    for (const auto& entry : m_views)
        if (entry->desc == desc)
            return &entry->view;

    auto entry = std::make_unique<Entry>();
    entry->desc = desc;
    entry->owner = std::make_unique<ogfx::ImageView>(
        ogfx::ImageViewDesc{image.get(), desc.type, desc.aspect, desc.base_mip_level, desc.mip_level_count,
                            desc.base_array_layer, desc.array_layer_count});

    entry->view = {image.get(), entry->owner.get(), version};
    auto* result = &entry->view;
    m_views.push_back(std::move(entry));

    return result;
}
} // namespace omega
