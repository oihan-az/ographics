#ifndef OMEGA_IMPORTING_REGISTER_ASSET_FILE_IMPORTERS_HPP
#define OMEGA_IMPORTING_REGISTER_ASSET_FILE_IMPORTERS_HPP

namespace omega
{
class GraphicsAssetSystem;

namespace importing
{
class AssetFileImporter;
void register_asset_file_importers(AssetFileImporter& importer, GraphicsAssetSystem& assets);
} // namespace importing
} // namespace omega

#endif // OMEGA_IMPORTING_REGISTER_ASSET_FILE_IMPORTERS_HPP
