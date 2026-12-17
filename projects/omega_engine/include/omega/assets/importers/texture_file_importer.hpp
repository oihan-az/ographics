#ifndef OMEGA_TEXTURE_FILE_IMPORTER_HPP
#define OMEGA_TEXTURE_FILE_IMPORTER_HPP

namespace omega
{

class AssetFileImporter;
class GraphicsAssetSystem;

void register_texture_file_importer(AssetFileImporter& importer, GraphicsAssetSystem& assets);

} // namespace omega

#endif // OMEGA_TEXTURE_FILE_IMPORTER_HPP
