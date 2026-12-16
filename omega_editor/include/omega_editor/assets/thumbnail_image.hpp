#ifndef OMEGA_EDITOR_THUMBNAIL_IMAGE_HPP
#define OMEGA_EDITOR_THUMBNAIL_IMAGE_HPP

#include <ogfx/image.hpp>
#include <ogfx/image_view.hpp>

#include <imgui.h>

#include <cstdint>
#include <memory>
#include <optional>
#include <vector>

namespace omega
{

class GraphicsSystem;

} // namespace omega

namespace omega_editor
{

class ImGuiLayer;

struct ThumbnailImageDesc
{
    uint32_t width = 128;
    uint32_t height = 128;

    ogfx::Format format = ogfx::Format::RGBA8_UNORM;
};

struct ThumbnailImage
{
    ThumbnailImage(ImGuiLayer& imgui, uint32_t frame_count);
    ~ThumbnailImage();

    ThumbnailImage(const ThumbnailImage&) = delete;
    ThumbnailImage& operator=(const ThumbnailImage&) = delete;

    ImGuiLayer& imgui;

    std::unique_ptr<ogfx::Image> image;
    std::unique_ptr<ogfx::ImageView> view;

    std::optional<ImTextureID> texture_id;

    std::vector<uint8_t> in_flight;

    bool is_in_flight() const;
};

std::unique_ptr<ThumbnailImage> create_thumbnail_image(omega::GraphicsSystem& graphics, ImGuiLayer& imgui,
                                                       const ThumbnailImageDesc& desc);

} // namespace omega_editor

#endif // OMEGA_EDITOR_THUMBNAIL_IMAGE_HPP
