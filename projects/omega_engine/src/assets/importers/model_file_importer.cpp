#include <omega/assets/importers/model_file_importer.hpp>
#include <omega/assets/asset_file_importer.hpp>
#include <omega/model/model_system.hpp>

#include <stdexcept>

namespace omega
{

void register_model_file_importer(AssetFileImporter& importer, ModelSystem& models)
{
    importer.register_importer<ModelHandle>({".obj", ".fbx", ".gltf", ".glb", ".dae"},
                                            [&models](AssetImportContext& context, const std::filesystem::path& path)
                                            {
                                                const auto handle = context.create<ModelHandle>(
                                                    [&]
                                                    {
                                                        const auto model = models.load(path);
                                                        if (!models.is_valid(model))
                                                            throw std::runtime_error("Failed to register model");
                                                        return model;
                                                    },
                                                    [&models](ModelHandle created)
                                                    { models.rollback_import(created); });

                                                return std::vector{handle};
                                            });
}

} // namespace omega
