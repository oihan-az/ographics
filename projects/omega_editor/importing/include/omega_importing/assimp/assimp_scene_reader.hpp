#ifndef OMEGA_IMPORTING_ASSIMP_SCENE_READER_HPP
#define OMEGA_IMPORTING_ASSIMP_SCENE_READER_HPP

#include <omega_importing/imported_model.hpp>
#include <omega_importing/imported_geometry.hpp>

#include <omega_importing/assimp/assimp_import_settings.hpp>
#include <filesystem>
#include <functional>

struct aiMaterial;

namespace omega::importing
{

class AssimpTextureReader;

using AssimpMaterialReader = std::function<std::any(const aiMaterial&, AssimpTextureReader&)>;

ImportedModel read_assimp_scene(const std::filesystem::path& path, const AssimpMaterialReader& read_material,
                                const AssimpImportSettings& settings = {});
std::vector<ImportedGeometry> read_assimp_meshes(const std::filesystem::path& path);

} // namespace omega::importing

#endif // OMEGA_IMPORTING_ASSIMP_SCENE_READER_HPP
