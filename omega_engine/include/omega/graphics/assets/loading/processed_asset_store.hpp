#ifndef OMEGA_GRAPHICS_PROCESSED_ASSET_STORE_HPP
#define OMEGA_GRAPHICS_PROCESSED_ASSET_STORE_HPP

#include <omega/graphics/assets/assets/mesh/mesh_metadata.hpp>
#include <omega/graphics/assets/assets/texture/texture_metadata.hpp>
#include <omega/graphics/assets/loading/asset_source.hpp>

#include <memory>
#include <filesystem>

namespace omega
{

class ProcessedAssetStore
{
    struct Directory;
    struct File;

  public:
    explicit ProcessedAssetStore(const std::filesystem::path& root = std::filesystem::temp_directory_path());
    AssetSource<MeshAsset> store(const MeshAsset&);
    AssetSource<TextureAsset> store(const TextureAsset&);

  private:
    std::shared_ptr<Directory> m_directory;
    uint64_t m_sequence = 0;
    std::shared_ptr<File> next_file();
};

} // namespace omega

#endif // OMEGA_GRAPHICS_PROCESSED_ASSET_STORE_HPP
