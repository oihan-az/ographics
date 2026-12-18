#ifndef OMEGA_GRAPHICS_ASSET_TEXTURE_GPU_REPRESENTATION_HPP
#define OMEGA_GRAPHICS_ASSET_TEXTURE_GPU_REPRESENTATION_HPP

#include <omega_graphics/assets/assets/texture/texture_metadata.hpp>

#include <ogfx/image.hpp>
#include <ogfx/image_view.hpp>

#include <memory>
#include <vector>

namespace omega
{

struct GpuTextureView
{
    const ogfx::Image* image = nullptr;
    const ogfx::ImageView* view = nullptr;
    uint64_t version = 0;
};

struct GpuTextureRepresentation
{
    std::unique_ptr<ogfx::Image> image;
    uint64_t version = 0;
    uint64_t bytes = 0;
    const GpuTextureView* get_view(const TextureMetadata&, const TextureViewDesc&);

  private:
    struct Entry
    {
        TextureViewDesc desc;
        std::unique_ptr<ogfx::ImageView> owner;
        GpuTextureView view;
    };

    std::vector<std::unique_ptr<Entry>> m_views;
};

} // namespace omega

#endif // OMEGA_GRAPHICS_ASSET_TEXTURE_GPU_REPRESENTATION_HPP
