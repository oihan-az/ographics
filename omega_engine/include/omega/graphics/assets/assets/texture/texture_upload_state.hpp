#ifndef OMEGA_GRAPHICS_TEXTURE_UPLOAD_STATE_HPP
#define OMEGA_GRAPHICS_TEXTURE_UPLOAD_STATE_HPP

#include <omega/graphics/assets/assets/texture/gpu_texture_representation.hpp>
#include <omega/graphics/assets/upload/upload_progress.hpp>

#include <vector>

namespace omega::asset_detail
{

struct TextureUploadState
{
    std::shared_ptr<GpuTextureRepresentation> destination;

    UploadCursor cursor;

    std::vector<size_t> subresource_order;

    size_t base_subresource_count = 0;

    bool generate_mipmaps = false;
};

} // namespace omega::asset_detail

#endif