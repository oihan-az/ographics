#ifndef OMEGA_EDITOR_SCENE_TEMPLATE_CONTEXT_HPP
#define OMEGA_EDITOR_SCENE_TEMPLATE_CONTEXT_HPP

#include <filesystem>

namespace omega
{

class EntitySystem;
class ComponentSystem;
class PrefabSystem;
namespace importing
{
class AssetFileImporter;
} // namespace importing
class ProjectAssetSystem;

} // namespace omega

namespace omega_editor
{

struct SceneTemplateContext
{
    omega::EntitySystem& entities;
    omega::ComponentSystem& components;
    omega::importing::AssetFileImporter& importer;
    omega::PrefabSystem& prefabs;
    omega::ProjectAssetSystem& assets;
    const std::filesystem::path& asset_directory;
    std::filesystem::path project_directory{};
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_SCENE_TEMPLATE_CONTEXT_HPP
