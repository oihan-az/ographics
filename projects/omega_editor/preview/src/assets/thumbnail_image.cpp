#include <omega_editor/assets/thumbnail_image.hpp>
#include <omega_editor/ui/imgui_layer.hpp>

#include <omega_graphics/graphics_system.hpp>

#include <algorithm>

namespace omega_editor
{

ThumbnailImage::ThumbnailImage(ImGuiLayer& imgui, uint32_t frame_count) : imgui(imgui), in_flight(frame_count, 0) {}

ThumbnailImage::~ThumbnailImage()
{
    if (texture_id)
        imgui.unregister_image(*texture_id);

    view.reset();
    image.reset();
}

bool ThumbnailImage::is_in_flight() const
{
    return std::any_of(in_flight.begin(), in_flight.end(), [](uint8_t value) { return value != 0; });
}

std::unique_ptr<ThumbnailImage> create_thumbnail_image(omega::GraphicsSystem& graphics, ImGuiLayer& imgui,
                                                       const ThumbnailImageDesc& desc)
{
    auto thumbnail = std::make_unique<ThumbnailImage>(imgui, graphics.max_frames_in_flight());

    // Image
    ogfx::ImageDesc image_desc{};
    image_desc.type = ogfx::ImageType::Image2D;
    image_desc.width = desc.width;
    image_desc.height = desc.height;
    image_desc.depth = 1;
    image_desc.mip_levels = 1;
    image_desc.array_layers = 1;
    image_desc.format = desc.format;
    image_desc.usage = ogfx::ImageUsage::TransferDst | ogfx::ImageUsage::Sampled;

    thumbnail->image = std::make_unique<ogfx::Image>(graphics.physical_device(), graphics.device(), image_desc);

    thumbnail->image->allocate_memory();
    thumbnail->image->bind_memory();

    // Image view
    ogfx::ImageViewDesc view_desc{};
    view_desc.image = thumbnail->image.get();
    view_desc.type = ogfx::ImageViewType::View2D;
    view_desc.aspect = ogfx::ImageAspect::Color;
    view_desc.base_mip_level = 0;
    view_desc.mip_level_count = 1;
    view_desc.base_array_layer = 0;
    view_desc.array_layer_count = 1;

    thumbnail->view = std::make_unique<ogfx::ImageView>(view_desc);

    // ImGui registration
    thumbnail->texture_id = imgui.register_image(*thumbnail->view);

    if (!thumbnail->texture_id)
        return nullptr;

    return thumbnail;
}

} // namespace omega_editor
