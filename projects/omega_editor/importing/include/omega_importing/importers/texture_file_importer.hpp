#ifndef OMEGA_IMPORTING_TEXTURE_FILE_IMPORTER_HPP
#define OMEGA_IMPORTING_TEXTURE_FILE_IMPORTER_HPP

namespace omega
{
class GraphicsAssetSystem;
} // namespace omega

namespace omega::importing
{

class AssetFileImporter;

void register_texture_file_importer(AssetFileImporter& importer, GraphicsAssetSystem& assets);

} // namespace omega::importing

#endif // OMEGA_IMPORTING_TEXTURE_FILE_IMPORTER_HPP
