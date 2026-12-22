#ifndef OGFX_TRANSFER_COMMANDS_HPP
#define OGFX_TRANSFER_COMMANDS_HPP

#include <ogfx/image_aspect.hpp>

#include <cstdint>

namespace ogfx
{

class Buffer;
class Image;

struct BufferToBufferCopyInfo
{
    Buffer* src_buffer = nullptr;
    Buffer* dst_buffer = nullptr;

    uint64_t src_offset = 0;
    uint64_t dst_offset = 0;
    uint64_t size = 0;
};

struct BufferToImageCopyInfo
{
    const Buffer* buffer = nullptr;

    uint64_t buffer_offset = 0;
    uint32_t buffer_row_length = 0;
    uint32_t buffer_image_height = 0;

    const Image* image = nullptr;

    uint32_t width = 0;
    uint32_t height = 0;
    uint32_t depth = 1;

    uint32_t mip_level = 0;
    uint32_t base_array_layer = 0;
    uint32_t array_layer_count = 1;

    ImageAspect aspect = ImageAspect::Color;

    int32_t image_offset_x = 0;
    int32_t image_offset_y = 0;
    int32_t image_offset_z = 0;
};

// Copy mip 0 of layer 0 from TransferSrc into a host-visible transfer destination
struct ImageToHostBufferCopyInfo
{
    const Image* image = nullptr;
    const Buffer* buffer = nullptr;
    ImageAspect aspect = ImageAspect::Color;
};

struct ImageToImageCopyInfo
{
    const Image* src_image = nullptr;
    uint32_t src_mip_level = 0;
    uint32_t src_base_array_layer = 0;
    ImageAspect src_aspect = ImageAspect::Color;

    const Image* dst_image = nullptr;
    uint32_t dst_mip_level = 0;
    uint32_t dst_base_array_layer = 0;
    ImageAspect dst_aspect = ImageAspect::Color;

    uint32_t width = 0;
    uint32_t height = 0;
    uint32_t depth = 1;
    uint32_t array_layer_count = 1;
};

enum class BlitFilter
{
    Nearest,
    Linear
};

struct ImageBlitInfo
{
    const Image* src_image = nullptr;
    const Image* dst_image = nullptr;

    uint32_t src_mip_level = 0;
    uint32_t src_base_array_layer = 0;

    uint32_t dst_mip_level = 0;
    uint32_t dst_base_array_layer = 0;

    ImageAspect src_aspect = ImageAspect::Color;
    ImageAspect dst_aspect = ImageAspect::Color;

    int32_t src_x = 0;
    int32_t src_y = 0;
    int32_t dst_x = 0;
    int32_t dst_y = 0;

    uint32_t src_width = 0;
    uint32_t src_height = 0;

    uint32_t dst_width = 0;
    uint32_t dst_height = 0;

    uint32_t depth = 1;
    uint32_t array_layer_count = 1;
    BlitFilter filter = BlitFilter::Nearest;
};

struct ImageClearInfo
{
    const Image* image = nullptr;

    float color[4] = {0.0f, 0.0f, 0.0f, 1.0f};

    uint32_t base_mip_level = 0;
    uint32_t mip_level_count = 1;

    uint32_t base_array_layer = 0;
    uint32_t array_layer_count = 1;
};

struct GenerateMipmapsInfo
{
    const Image* image = nullptr;
};

} // namespace ogfx

#endif // OGFX_TRANSFER_COMMANDS_HPP
