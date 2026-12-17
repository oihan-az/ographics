#ifndef OMEGA_MESH_FILE_IMPORTER_HPP
#define OMEGA_MESH_FILE_IMPORTER_HPP

namespace omega
{

class AssetFileImporter;
class GraphicsAssetSystem;

void register_mesh_file_importer(AssetFileImporter& importer, GraphicsAssetSystem& assets);

} // namespace omega

#endif // OMEGA_MESH_FILE_IMPORTER_HPP
