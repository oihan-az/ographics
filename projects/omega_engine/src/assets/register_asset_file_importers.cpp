#include <omega/assets/register_asset_file_importers.hpp>

#include <omega/assets/importers/mesh_file_importer.hpp>
#include <omega/assets/importers/model_file_importer.hpp>
#include <omega/assets/importers/texture_file_importer.hpp>

namespace omega
{

void register_asset_file_importers(AssetFileImporter& importer, GraphicsAssetSystem& assets, ModelSystem& models)
{
    register_texture_file_importer(importer, assets);
    register_mesh_file_importer(importer, assets);
    register_model_file_importer(importer, models);
}

} // namespace omega
