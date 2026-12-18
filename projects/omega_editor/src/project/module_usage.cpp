#include <omega_editor/project/module_usage.hpp>
#include <omega_editor/scene/scene_document.hpp>

#include <omega_ecs/component/component_system.hpp>
#include <omega_project/project.hpp>
#include <omega_scene/prefab/prefab_system.hpp>
#include <omega_serialization/entity_hierarchy/entity_hierarchy_serializer.hpp>

#include <algorithm>

namespace omega_editor
{

ModuleLocks find_used_modules(std::span<const ModuleTypes> modules, const omega::ComponentSystem& components,
                              SceneDocument& scene, const omega::PersistentAssetRegistry& registry,
                              const omega::PrefabSystem& prefabs, const omega::Project& project)
{
    ModuleLocks used;
    if (modules.empty())
        return used;

    const auto check_hierarchy = [&](const omega::EntityHierarchyDesc& hierarchy, const std::string& location)
    {
        for (const auto& entity : hierarchy.entities)
        {
            for (const auto& module : modules)
            {
                const bool present = std::ranges::any_of(entity.components, [&](const auto& component)
                                                         { return module.components.contains(component.first); });
                if (present)
                    used.try_emplace(module.id, location);
            }
        }
    };

    scene.synchronize();
    const auto& storages = components.storages();
    for (const auto& module : modules)
    {
        for (const auto& [key, type] : module.components)
        {
            const auto storage = storages.find(type);
            if (storage == storages.end())
                continue;

            const bool present = std::ranges::any_of(scene.scene().entities(), [&](const auto& entity)
                                                     { return storage->second->contains(entity.first); });
            if (present)
            {
                used.try_emplace(module.id, "Used by a component in the open scene");
                break;
            }
        }
    }

    for (const auto& [id, asset] : registry.entries())
    {
        for (const auto& module : modules)
        {
            if (std::ranges::find(module.assets, asset.type) != module.assets.end())
                used.try_emplace(module.id, "Used by asset " + asset.name);
        }

        if (asset.type == "prefab" && !asset.pending)
        {
            check_hierarchy(omega::EntityHierarchySerializer::deserialize(asset.data.at("entities")),
                            "Used by prefab " + asset.name);
        }
    }

    prefabs.for_each([&](omega::PrefabHandle, const omega::PrefabAsset& prefab)
                     { check_hierarchy(prefab.hierarchy, "Used by prefab " + prefab.name); });

    if (std::filesystem::exists(project.scenes_directory()))
    {
        for (const auto& entry : std::filesystem::recursive_directory_iterator(project.scenes_directory()))
        {
            if (!entry.is_symlink() && entry.is_regular_file() && entry.path().extension() == ".scene")
                check_hierarchy(omega::SceneSerializer::load(entry.path()),
                                "Used by scene " + entry.path().filename().string());
        }
    }

    return used;
}

} // namespace omega_editor
