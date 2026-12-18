#ifndef OMEGA_EDITOR_MODULE_USAGE_HPP
#define OMEGA_EDITOR_MODULE_USAGE_HPP

#include <map>
#include <span>
#include <string>
#include <typeindex>
#include <vector>

namespace omega
{

class ComponentSystem;
class PersistentAssetRegistry;
class PrefabSystem;
class Project;

} // namespace omega

namespace omega_editor
{

class SceneDocument;

struct ModuleTypes
{
    std::string id;
    std::map<std::string, std::type_index> components;
    std::vector<std::string> assets;
};

using ModuleLocks = std::map<std::string, std::string>;

ModuleLocks find_used_modules(std::span<const ModuleTypes> modules, const omega::ComponentSystem& components,
                              SceneDocument& scene, const omega::PersistentAssetRegistry& registry,
                              const omega::PrefabSystem& prefabs, const omega::Project& project);

} // namespace omega_editor

#endif // OMEGA_EDITOR_MODULE_USAGE_HPP
