#ifndef OMEGA_EDITOR_TEXTURE_PREVIEW_FORMAT_HPP
#define OMEGA_EDITOR_TEXTURE_PREVIEW_FORMAT_HPP

#include <ogfx/format.hpp>

#include <array>
#include <cstddef>
#include <cstdint>

namespace omega_editor
{

enum class PreviewComponentType
{
    UNorm,
    SNorm,
    UInt,
    SInt,
    Float,

    Depth24Stencil8,
    Depth32FloatStencil8
};

struct PreviewFormat
{
    uint32_t channels = 0;
    uint32_t component_size = 0;

    PreviewComponentType type = PreviewComponentType::UNorm;

    bool bgra = false;

    bool is_valid() const
    {
        return channels != 0 && component_size != 0;
    }

    uint32_t pixel_size() const
    {
        return channels * component_size;
    }
};

using PreviewPixel = std::array<uint8_t, 4>;

PreviewFormat get_preview_format(ogfx::Format format);

PreviewPixel decode_preview_pixel(const std::byte* data, const PreviewFormat& format);

} // namespace omega_editor

#endif // OMEGA_EDITOR_TEXTURE_PREVIEW_FORMAT_HPP