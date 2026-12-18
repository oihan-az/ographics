#include <omega_importing/register_asset_file_importers.hpp>

#include <omega_importing/importers/mesh_file_importer.hpp>
#include <omega_importing/importers/texture_file_importer.hpp>

namespace omega::importing
{

void register_asset_file_importers(AssetFileImporter& importer, GraphicsAssetSystem& assets)
{
    register_texture_file_importer(importer, assets);
    register_mesh_file_importer(importer, assets);
}

} // namespace omega::importing
