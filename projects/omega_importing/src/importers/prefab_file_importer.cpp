#include <omega_importing/importers/prefab_file_importer.hpp>
#include <omega_importing/assimp/assimp_scene_reader.hpp>
#include <omega_importing/assimp/materials/pbr_opaque_material_reader.hpp>
#include <omega_importing/model/prefab_importer.hpp>
#include <omega_importing/model/materials/pbr_opaque_model_material.hpp>

#include <memory>

namespace omega::importing
{

void register_prefab_file_importer(AssetFileImporter& importer, GraphicsAssetSystem& assets, PrefabSystem& prefabs,
                                   const ComponentSerializationRegistry& serializers)
{
    auto adapter = std::make_shared<PrefabImporter>(assets, prefabs, serializers);
    register_pbr_opaque_model_material(adapter->materials());
    register_pbr_opaque_model_primitive(adapter->primitives());

    importer.register_prepared_importer<PrefabHandle>(
        {".obj", ".fbx", ".gltf", ".glb", ".dae"}, [](const std::filesystem::path& path)
        { return PrefabImporter::prepare(read_assimp_scene(path, read_assimp_pbr_opaque_material)); },
        [adapter](AssetImportContext& context, PreparedModel prepared)
        { return std::vector{adapter->finalize(context, std::move(prepared))}; });
}

} // namespace omega::importing
