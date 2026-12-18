#include <omega_editor/asset_authoring/authorers/prefab_authoring.hpp>
#include <omega_editor/asset_authoring/asset_authoring_registry.hpp>

#include <omega_scene/prefab/prefab_system.hpp>

#include <stdexcept>
#include <utility>

namespace omega_editor
{

void register_prefab_authoring(AssetAuthoringRegistry& registry, omega::PrefabSystem& prefabs)
{
    registry.register_type<omega::PrefabHandle>(
        "Prefab",
        {.duplicate = [&prefabs](AssetAuthoringContext& context, omega::PrefabHandle source, std::string name)
         {
             const auto* asset = prefabs.get(source);
             if (!asset)
                 throw std::invalid_argument("Invalid prefab");

             return context.create<omega::PrefabHandle>(std::move(name),
                                                        [&prefabs, copy = *asset](std::string unique_name) mutable
                                                        {
                                                            copy.name = std::move(unique_name);
                                                            return prefabs.create(std::move(copy));
                                                        });
         }});
}

omega::PrefabHandle capture_prefab(AssetAuthoringRegistry& registry, omega::PrefabSystem& prefabs, omega::Entity root,
                                   std::string name)
{
    return registry.author<omega::PrefabHandle>(std::move(name), [&prefabs, root](std::string unique_name)
                                                { return prefabs.capture(root, std::move(unique_name)); });
}

} // namespace omega_editor
