#ifndef OMEGA_IMPORTING_PREFAB_FILE_IMPORTER_HPP
#define OMEGA_IMPORTING_PREFAB_FILE_IMPORTER_HPP

#include <omega_importing/assimp/assimp_scene_reader.hpp>

namespace omega
{
class GraphicsAssetSystem;
class PrefabSystem;
class ComponentSerializationRegistry;

namespace importing
{
class AssetFileImporter;
class PrefabImporter;

void register_prefab_file_importer(AssetFileImporter& importer, GraphicsAssetSystem& assets, PrefabSystem& prefabs,
                                   const ComponentSerializationRegistry& serializers,
                                   AssimpMaterialReader read_material, void (*configure)(PrefabImporter&));
} // namespace importing
} // namespace omega

#endif // OMEGA_IMPORTING_PREFAB_FILE_IMPORTER_HPP
