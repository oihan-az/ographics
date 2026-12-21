#include <omega/engine/engine.hpp>
#include <omega_editor/panels/asset_browser_panel.hpp>

#include <omega_scene/prefab/prefab_system.hpp>

#include <imgui.h>

#include <string>
#include <utility>

namespace omega_editor
{

void AssetBrowserPanel::collect_prefabs(Items& items) const
{

    m_engine.prefabs().for_each(
        [&](omega::PrefabHandle handle, const omega::PrefabAsset& prefab)
        {
            const auto key = widgets::asset_browser_key(handle);
            if (!in_folder(key))
                return;
            widgets::AssetBrowserItem item{};
            item.key = key;
            item.name = prefab.name.empty() ? "Prefab " + std::to_string(handle.index) : prefab.name;
            items.push_back(std::move(item));
        });
}

void AssetBrowserPanel::describe_prefab(widgets::AssetBrowserItem& item, bool columns) const
{
    const auto* asset = m_engine.prefabs().get({item.key.index, item.key.generation});
    if (!asset)
        return;
    const auto& prefab = *asset;

    size_t component_count = 0;
    for (const auto& entity : prefab.hierarchy.entities)
        component_count += entity.components.size();

    item.subtitle = std::to_string(prefab.hierarchy.entities.size()) + " entities";

    item.detail = std::to_string(component_count) + " components";

    item.status_color = ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled);

    item.preview_aspect = 1.0f;

    if (!columns)
        return;
    item.cells = {{std::to_string(prefab.hierarchy.entities.size()), std::nullopt},
                  {std::to_string(component_count), std::nullopt},
                  {std::to_string(prefab.references.size()), std::nullopt}};
}

void AssetBrowserPanel::render_prefab_overview()
{
    size_t prefab_count = 0;
    size_t entity_count = 0;

    m_engine.prefabs().for_each(
        [&](omega::PrefabHandle, const omega::PrefabAsset& prefab)
        {
            ++prefab_count;

            entity_count += prefab.hierarchy.entities.size();
        });

    ImGui::TextUnformatted("Prefab Statistics");

    ImGui::Separator();

    ImGui::Text("Registered: %zu", prefab_count);
    ImGui::Text("Entities: %zu", entity_count);
}

} // namespace omega_editor
