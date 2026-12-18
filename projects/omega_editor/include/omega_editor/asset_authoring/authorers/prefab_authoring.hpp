#ifndef OMEGA_EDITOR_PREFAB_AUTHORING_HPP
#define OMEGA_EDITOR_PREFAB_AUTHORING_HPP

#include <omega_ecs/entity/entity.hpp>
#include <omega_scene/prefab/prefab_handle.hpp>

#include <string>

namespace omega
{
class PrefabSystem;
} // namespace omega

namespace omega_editor
{
class AssetAuthoringRegistry;

void register_prefab_authoring(AssetAuthoringRegistry& registry, omega::PrefabSystem& prefabs);
omega::PrefabHandle capture_prefab(AssetAuthoringRegistry& registry, omega::PrefabSystem& prefabs, omega::Entity root,
                                   std::string name);
} // namespace omega_editor

#endif // OMEGA_EDITOR_PREFAB_AUTHORING_HPP
