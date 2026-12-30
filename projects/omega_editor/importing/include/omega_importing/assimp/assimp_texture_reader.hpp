#ifndef OMEGA_IMPORTING_ASSIMP_TEXTURE_READER_HPP
#define OMEGA_IMPORTING_ASSIMP_TEXTURE_READER_HPP

#include <omega_importing/imported_texture.hpp>
#include <omega_importing/imported_index.hpp>
#include <omega_importing/texture/texture_color_space.hpp>

#include <assimp/material.h>

#include <omega_importing/assimp/assimp_import_settings.hpp>
#include <filesystem>
#include <map>
#include <optional>
#include <utility>
#include <variant>

struct aiScene;
struct aiTexture;

namespace omega::importing
{

class AssimpTextureReader
{
  public:
    AssimpTextureReader(const aiScene& scene, const std::filesystem::path& directory,
                        std::vector<ImportedTexture>& textures, AssimpImportSettings settings = {});
    const AssimpImportSettings& settings() const { return m_settings; }
    bool has_cutout(uint32_t index) const;
    AssimpTextureReader(const AssimpTextureReader&) = delete;
    AssimpTextureReader& operator=(const AssimpTextureReader&) = delete;

    uint32_t read(const aiMaterial& material, aiTextureType type, TextureColorSpace color_space);

  private:
    using TextureSource = std::variant<std::filesystem::path, uint32_t>;
    using TextureKey = std::pair<TextureSource, TextureColorSpace>;

    std::optional<TextureSource> resolve_source(const aiMaterial& material, aiTextureType type) const;
    bool read_texture(const TextureSource& source, TextureAsset& texture) const;

    AssimpImportSettings m_settings;
    const aiScene& m_scene;
    std::filesystem::path m_directory;
    std::vector<ImportedTexture>& m_textures;
    std::map<TextureKey, uint32_t> m_indices;
};

} // namespace omega::importing

#endif // OMEGA_IMPORTING_ASSIMP_TEXTURE_READER_HPP
