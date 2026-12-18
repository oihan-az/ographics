#ifndef OMEGA_IMPORTING_PREFAB_FILE_IMPORTER_HPP
#define OMEGA_IMPORTING_PREFAB_FILE_IMPORTER_HPP

namespace omega
{
class GraphicsAssetSystem;
class PrefabSystem;
class ComponentSerializationRegistry;

namespace importing
{
class AssetFileImporter;

void register_prefab_file_importer(AssetFileImporter& importer, GraphicsAssetSystem& assets, PrefabSystem& prefabs,
                                   const ComponentSerializationRegistry& serializers);
} // namespace importing
} // namespace omega

#endif // OMEGA_IMPORTING_PREFAB_FILE_IMPORTER_HPP
