#ifndef OMEGA_REGISTER_ASSET_FILE_IMPORTERS_HPP
#define OMEGA_REGISTER_ASSET_FILE_IMPORTERS_HPP

namespace omega
{

class AssetFileImporter;
class GraphicsAssetSystem;
class ModelSystem;

void register_asset_file_importers(AssetFileImporter& importer, GraphicsAssetSystem& assets, ModelSystem& models);

} // namespace omega

#endif // OMEGA_REGISTER_ASSET_FILE_IMPORTERS_HPP
