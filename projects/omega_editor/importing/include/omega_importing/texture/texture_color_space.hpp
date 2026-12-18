#ifndef OMEGA_IMPORTING_TEXTURE_COLOR_SPACE_HPP
#define OMEGA_IMPORTING_TEXTURE_COLOR_SPACE_HPP

#include <omega_graphics/texture/texture_asset.hpp>

namespace omega::importing
{

enum class TextureColorSpace
{
    Linear,
    SRGB
};

// Select the sampling color space without modifying the decoded pixel values
inline void set_texture_color_space(TextureAsset& texture, TextureColorSpace color_space)
{
    if (color_space == TextureColorSpace::SRGB && texture.format == ogfx::Format::RGBA8_UNORM)
        texture.format = ogfx::Format::RGBA8_SRGB;
    else if (color_space == TextureColorSpace::Linear && texture.format == ogfx::Format::RGBA8_SRGB)
        texture.format = ogfx::Format::RGBA8_UNORM;
}

} // namespace omega::importing

#endif // OMEGA_IMPORTING_TEXTURE_COLOR_SPACE_HPP
