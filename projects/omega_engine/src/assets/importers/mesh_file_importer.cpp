#include <omega/assets/importers/mesh_file_importer.hpp>
#include <omega/assets/asset_file_importer.hpp>
#include <omega/assets/mesh_importer.hpp>
#include <omega/core/filesystem/path.hpp>
#include <omega/graphics/assets/graphics_asset_system.hpp>
#include <omega/graphics/assets/loading/processed_asset_store.hpp>

#include <utility>

namespace omega
{

void register_mesh_file_importer(AssetFileImporter& importer, GraphicsAssetSystem& assets)
{
    importer.register_importer<MeshHandle>(
        {".obj", ".fbx", ".gltf", ".glb", ".dae", ".ply", ".stl"},
        [&assets, store = ProcessedAssetStore{}](AssetImportContext& context, const std::filesystem::path& path) mutable
        {
            auto imported = MeshImporter::import(path);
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

} // namespace omega
