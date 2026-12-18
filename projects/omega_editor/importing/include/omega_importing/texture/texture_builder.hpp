#ifndef OMEGA_IMPORTING_TEXTURE_BUILDER_HPP
#define OMEGA_IMPORTING_TEXTURE_BUILDER_HPP

#include <omega_graphics/texture/texture_asset.hpp>

namespace omega::importing
{

TextureAsset make_texture_2d(uint32_t width, uint32_t height, ogfx::Format format, std::vector<std::byte> data);

} // namespace omega::importing

#endif // OMEGA_IMPORTING_TEXTURE_BUILDER_HPP
