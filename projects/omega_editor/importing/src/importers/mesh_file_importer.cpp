#include <omega_importing/importers/mesh_file_importer.hpp>
#include <omega_importing/asset_file_importer.hpp>
#include <omega_importing/assimp/assimp_scene_reader.hpp>
#include <omega/core/filesystem/path.hpp>
#include <omega_graphics/assets/graphics_asset_system.hpp>
#include <omega_graphics/assets/loading/processed_asset_store.hpp>

#include <utility>

namespace omega::importing
{

void register_mesh_file_importer(AssetFileImporter& importer, GraphicsAssetSystem& assets)
{
    importer.register_importer<MeshHandle>(
        {".obj", ".fbx", ".gltf", ".glb", ".dae", ".ply", ".stl"},
        [&assets, store = ProcessedAssetStore{}](AssetImportContext& context, const std::filesystem::path& path) mutable
        {
            auto imported = read_assimp_meshes(path);
            const std::string filename = path_to_utf8(path.stem());

            std::vector<MeshHandle> handles;
            handles.reserve(imported.size());

            for (size_t i = 0; i < imported.size(); ++i)
            {
                auto& geometry = imported[i];
                auto name = geometry.name.empty() ? filename : geometry.name;

                if (imported.size() > 1)
                    name += " [" + std::to_string(i + 1) + "]";

                auto metadata = describe_mesh(geometry.mesh);
                auto source = store.store(geometry.mesh);
                const auto handle = context.create<MeshHandle>(
                    [&] { return assets.create(std::move(metadata), std::move(source), {.name = std::move(name)}); },
                    [&assets](MeshHandle created) { assets.destroy(created); });

                handles.push_back(handle);
                geometry.mesh = {};
            }

            return handles;
        });
}

} // namespace omega::importing
