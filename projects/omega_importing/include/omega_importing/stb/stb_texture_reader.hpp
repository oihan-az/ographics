#ifndef OMEGA_IMPORTING_STB_TEXTURE_READER_HPP
#define OMEGA_IMPORTING_STB_TEXTURE_READER_HPP

#include <omega_graphics/texture/texture_asset.hpp>

#include <filesystem>
#include <span>

namespace omega::importing
{

bool read_stb_texture(const std::filesystem::path& path, TextureAsset& texture);
bool read_stb_texture(std::span<const std::byte> data, TextureAsset& texture);

} // namespace omega::importing

#endif // OMEGA_IMPORTING_STB_TEXTURE_READER_HPP
