#ifndef OMEGA_ASSET_FILE_IMPORTER_HPP
#define OMEGA_ASSET_FILE_IMPORTER_HPP

#include <omega/mesh/mesh_handle.hpp>
#include <omega/model/model_handle.hpp>
#include <omega/texture/texture_handle.hpp>

#include <omega/graphics/assets/loading/processed_asset_store.hpp>

#include <filesystem>
#include <span>
#include <string_view>
#include <vector>

namespace omega
{

class GraphicsAssetSystem;
class ModelSystem;
class ProjectAssetSystem;

enum class AssetFileType
{
    Texture,
    Mesh,
    Model
};

class AssetFileImporter
{
  public:
    AssetFileImporter(GraphicsAssetSystem& assets, ModelSystem& models, ProjectAssetSystem* project_assets = nullptr);

    [[nodiscard]]
    static std::span<const std::string_view> supported_extensions(AssetFileType type);

    [[nodiscard]]
    static bool supports(AssetFileType type, const std::filesystem::path& path);

    TextureHandle import_texture(const std::filesystem::path& path);

    std::vector<MeshHandle> import_meshes(const std::filesystem::path& path);

    ModelHandle import_model(const std::filesystem::path& path);

  private:
    static void validate_file(AssetFileType type, const std::filesystem::path& path);

    GraphicsAssetSystem& m_assets;

    ModelSystem& m_models;

    ProjectAssetSystem* m_project_assets;

    ProcessedAssetStore m_store;
};

} // namespace omega

#endif // OMEGA_ASSET_FILE_IMPORTER_HPP
