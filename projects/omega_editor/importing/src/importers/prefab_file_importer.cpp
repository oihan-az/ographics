#include <omega_importing/importers/prefab_file_importer.hpp>
#include <omega_importing/assimp/assimp_scene_reader.hpp>
#include <omega_importing/model/prefab_importer.hpp>

#include <memory>
#include <stdexcept>
#include <utility>

namespace omega::importing
{

void register_prefab_file_importer(AssetFileImporter& importer, GraphicsAssetSystem& assets, PrefabSystem& prefabs,
                                   const ComponentSerializationRegistry& serializers,
                                   AssimpMaterialReader read_material, void (*configure)(PrefabImporter&))
{
    if (!read_material || !configure)
        throw std::invalid_argument("Prefab import requires material reading and importer configuration");

    auto adapter = std::make_shared<PrefabImporter>(assets, prefabs, serializers);
    configure(*adapter);

    importer.register_prepared_importer<PrefabHandle>(
        {".obj", ".fbx", ".gltf", ".glb", ".dae"},
        [read_material = std::move(read_material)](const std::filesystem::path& path, const std::any& options)
        {
            if (!options.has_value())
                return PrefabImporter::prepare(read_assimp_scene(path, read_material));
            const auto* settings = std::any_cast<AssimpImportSettings>(&options);
            if (!settings)
                throw std::invalid_argument("Expected Assimp import settings");
            return PrefabImporter::prepare(read_assimp_scene(path, read_material, *settings));
        },
        [adapter](AssetImportContext& context, PreparedModel prepared)
        { return std::vector{adapter->finalize(context, std::move(prepared))}; });
}

} // namespace omega::importing
