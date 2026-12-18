#ifndef OMEGA_IMPORTING_MESH_FILE_IMPORTER_HPP
#define OMEGA_IMPORTING_MESH_FILE_IMPORTER_HPP

namespace omega
{
class GraphicsAssetSystem;
} // namespace omega

namespace omega::importing
{

class AssetFileImporter;

void register_mesh_file_importer(AssetFileImporter& importer, GraphicsAssetSystem& assets);

} // namespace omega::importing

#endif // OMEGA_IMPORTING_MESH_FILE_IMPORTER_HPP
