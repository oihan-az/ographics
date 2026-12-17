#ifndef OMEGA_EDITOR_SCENE_TEMPLATE_CONTEXT_HPP
#define OMEGA_EDITOR_SCENE_TEMPLATE_CONTEXT_HPP

#include <filesystem>

namespace omega
{

class EntitySystem;
class ComponentSystem;
class ModelImporter;
class ModelSystem;
class ProjectAssetSystem;

} // namespace omega

namespace omega_editor
{

struct SceneTemplateContext
{
    omega::EntitySystem& entities;
    omega::ComponentSystem& components;
    omega::ModelImporter& importer;
    omega::ModelSystem& models;
    omega::ProjectAssetSystem& assets;
    const std::filesystem::path& asset_directory;
};

} // namespace omega_editor

#endif // OMEGA_EDITOR_SCENE_TEMPLATE_CONTEXT_HPP
