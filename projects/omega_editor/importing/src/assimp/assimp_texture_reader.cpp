#include <omega_importing/assimp/assimp_texture_reader.hpp>
#include <omega_importing/stb/stb_texture_reader.hpp>
#include <omega_importing/texture/texture_builder.hpp>

#include <assimp/scene.h>
#include "dds_texture_reader.hpp"

#include <limits>
#include <stdexcept>
#include <utility>

namespace omega::importing
{

namespace
{

bool read_embedded_texture(const aiTexture& source, TextureAsset& texture)
{
    if (!source.pcData || source.mWidth == 0)
        return false;

    // Compressed embedded images are ordinary encoded image data
    if (source.mHeight == 0)
    {
        const auto* data = reinterpret_cast<const std::byte*>(source.pcData);
        return read_stb_texture(std::span<const std::byte>{data, source.mWidth}, texture);
    }

    // Convert raw Assimp BGRA texels to RGBA
    constexpr size_t bytes_per_pixel = 4;
    const uint64_t pixel_count = static_cast<uint64_t>(source.mWidth) * source.mHeight;
    if (pixel_count > std::numeric_limits<size_t>::max() / bytes_per_pixel)
        return false;

    std::vector<std::byte> data(static_cast<size_t>(pixel_count) * bytes_per_pixel);
    auto* destination = reinterpret_cast<uint8_t*>(data.data());
    for (size_t i = 0; i < pixel_count; ++i)
    {
        const aiTexel& texel = source.pcData[i];
        destination[i * 4 + 0] = texel.r;
        destination[i * 4 + 1] = texel.g;
        destination[i * 4 + 2] = texel.b;
        destination[i * 4 + 3] = texel.a;
    }

    texture = make_texture_2d(source.mWidth, source.mHeight, ogfx::Format::RGBA8_UNORM, std::move(data));
    return true;
}

} // namespace

AssimpTextureReader::AssimpTextureReader(const aiScene& scene, const std::filesystem::path& directory,
                                         std::vector<ImportedTexture>& textures, AssimpImportSettings settings)
    : m_settings(std::move(settings)), m_scene(scene), m_directory(directory), m_textures(textures)
{
}

// Optional detection for formats without explicit alpha modes
bool AssimpTextureReader::has_cutout(uint32_t index) const
{
    if (index >= m_textures.size())
        return false;
    const auto& texture = m_textures[index].texture;
    if (texture.format != ogfx::Format::RGBA8_SRGB || texture.subresources.empty())
        return false;
    const auto& data = texture.subresources[0].data;
    bool clear = false, solid = false;
    for (size_t i = 3; i < data.size(); i += 4)
    {
        clear |= data[i] == std::byte{0};
        solid |= data[i] == std::byte{255};
        if (clear && solid)
            return true;
    }
    return false;
}

uint32_t AssimpTextureReader::read(const aiMaterial& material, aiTextureType type, TextureColorSpace color_space)
{
    const auto source = resolve_source(material, type);
    if (!source)
        return invalid_imported_index;

    const TextureKey key{*source, color_space};
    if (const auto it = m_indices.find(key); it != m_indices.end())
        return it->second;

    if (m_textures.size() >= invalid_imported_index)
        throw std::overflow_error("Too many imported textures");

    TextureAsset texture;
    if (!read_texture(*source, texture))
    {
        if (m_settings.require_textures)
        {
            const auto* path = std::get_if<std::filesystem::path>(&*source);
            throw std::runtime_error("Cannot decode texture: " + (path ? path->string() : std::string("embedded")));
        }
        return invalid_imported_index;
    }

    set_texture_color_space(texture, color_space);

    const auto index = static_cast<uint32_t>(m_textures.size());
    m_textures.push_back({.texture = std::move(texture)});
    m_indices.emplace(key, index);
    return index;
}

std::optional<AssimpTextureReader::TextureSource> AssimpTextureReader::resolve_source(const aiMaterial& material,
                                                                                      aiTextureType type) const
{
    aiString source;
    if (material.GetTexture(type, 0, &source) != AI_SUCCESS)
        return std::nullopt;

    // Resolve embedded textures before treating the source as a path
    const auto [embedded, embedded_index] = m_scene.GetEmbeddedTextureAndIndex(source.C_Str());
    if (embedded && embedded_index >= 0)
        return TextureSource{static_cast<uint32_t>(embedded_index)};

    if (source.C_Str()[0] == '*')
        return std::nullopt;

    std::string filename(source.C_Str());
    std::replace(filename.begin(), filename.end(), '\\', '/');
    std::filesystem::path path(filename);
    if (path.is_relative())
        path = m_directory / path;

    return TextureSource{path.lexically_normal()};
}

bool AssimpTextureReader::read_texture(const TextureSource& source, TextureAsset& texture) const
{
    if (const auto* path = std::get_if<std::filesystem::path>(&source))
    {
        if (path->extension() == ".dds" || path->extension() == ".DDS")
        {
            texture = dds::read_dds(*path, m_settings.invert_bc5_green);
            return true;
        }
        return read_stb_texture(*path, texture);
    }

    const uint32_t index = std::get<uint32_t>(source);
    if (index >= m_scene.mNumTextures || !m_scene.mTextures || !m_scene.mTextures[index])
        return false;

    return read_embedded_texture(*m_scene.mTextures[index], texture);
}

} // namespace omega::importing
