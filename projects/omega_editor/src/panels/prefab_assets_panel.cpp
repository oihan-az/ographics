#include <omega_editor/panels/prefab_assets_panel.hpp>

#include <omega_editor/assets/rendered_thumbnail_cache.hpp>
#include <omega_editor/widgets/inspector.hpp>
#include <omega_editor/panels/hierarchy_panel.hpp>
#include <omega_editor/widgets/entity_drag_drop.hpp>
#include <omega_editor/widgets/prefab_drag_drop.hpp>
#include <omega_editor/widgets/asset_toolbar.hpp>

#include <omega_scene/prefab/prefab_system.hpp>

#include <imgui.h>
#include <imgui_internal.h>

#include <string>
#include <utility>
#include <variant>

namespace omega_editor
{

PrefabAssetsPanel::PrefabAssetsPanel(const omega::PrefabSystem& prefabs, EditorSelection& selection,
                                     omega::importing::AssetFileImporter& importer, HierarchyPanel& hierarchy)
    : AssetImportPanel(importer), m_prefabs(prefabs), m_selection(selection), m_hierarchy(hierarchy)
{
}

const char* PrefabAssetsPanel::title() const
{
    return "Prefabs";
}

void PrefabAssetsPanel::set_thumbnail_cache(RenderedThumbnailCache& cache)
{
    m_thumbnails = &cache;
}

std::optional<ImTextureID> PrefabAssetsPanel::get_thumbnail(omega::PrefabHandle handle, bool priority)
{
    if (!m_thumbnails || !m_prefabs.is_valid(handle))
        return std::nullopt;

    return m_thumbnails->get_thumbnail(widgets::asset_browser_key(handle), priority);
}

bool PrefabAssetsPanel::select(omega::PrefabHandle handle)
{
    if (!m_prefabs.is_valid(handle))
        return false;

    m_browser.clear_search();

    m_selection.select_asset(handle);

    return true;
}

void PrefabAssetsPanel::render()
{
    ImGui::PushID(this);

    m_browser.render_toolbar();

    widgets::asset_info_button([this]() { render_overview(); });

    const auto items = collect_assets();

    std::optional<widgets::AssetBrowserKey> selection;

    if (const auto prefab = m_selection.asset<omega::PrefabHandle>())
    {
        if (m_prefabs.is_valid(*prefab))
            selection = widgets::asset_browser_key(*prefab);
    }

    const ImVec2 origin = ImGui::GetCursorScreenPos();
    const ImVec2 size = ImGui::GetContentRegionAvail();
    const ImRect drop_area{origin, {origin.x + size.x, origin.y + size.y}};
    const auto result = m_browser.render(
        items,

        {"Entities", "Components", "References"},

        selection,

        [this](const widgets::AssetBrowserKey& key) { return get_thumbnail({key.index, key.generation}); },

        [this](const widgets::AssetBrowserKey& key)
        {
            const omega::PrefabHandle handle{key.index, key.generation};

            if (const auto* prefab = m_prefabs.get(handle))
            {
                widgets::begin_prefab_drag(handle, *prefab);
            }
        });

    if (const auto authored = m_browser.take_authored_asset())
        select(omega::PrefabHandle{authored->index, authored->generation});
    else if (result && result != selection)
    {
        const omega::PrefabHandle handle{result->index, result->generation};

        if (m_prefabs.is_valid(handle))
            m_selection.select_asset(handle);
    }

    if (const auto entity = widgets::dragged_entity(ImGui::GetDragDropPayload());
        entity && ImGui::BeginDragDropTargetCustom(drop_area, ImGui::GetID("CreatePrefabDrop")))
    {
        if (m_hierarchy.can_create_prefab(*entity))
        {
            if (const auto* payload = ImGui::AcceptDragDropPayload(widgets::entity_payload_type);
                payload && payload->IsDelivery())
                m_hierarchy.create_prefab(*entity);
        }
        ImGui::EndDragDropTarget();
    }

    ImGui::PopID();
}

void PrefabAssetsPanel::render_overview()
{
    size_t prefab_count = 0;
    size_t entity_count = 0;

    m_prefabs.for_each(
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

std::vector<widgets::AssetBrowserItem> PrefabAssetsPanel::collect_assets() const
{
    std::vector<widgets::AssetBrowserItem> items;

    m_prefabs.for_each(
        [&](omega::PrefabHandle handle, const omega::PrefabAsset& prefab)
        {
            widgets::AssetBrowserItem item{};

            size_t component_count = 0;
            for (const auto& entity : prefab.hierarchy.entities)
                component_count += entity.components.size();

            item.key = widgets::asset_browser_key(handle);

            item.name = prefab.name.empty() ? "Prefab " + std::to_string(handle.index) : prefab.name;

            item.subtitle = std::to_string(prefab.hierarchy.entities.size()) + " entities";

            item.detail = std::to_string(component_count) + " components";

            item.status_color = ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled);

            item.preview_aspect = 1.0f;

            item.cells = {{std::to_string(prefab.hierarchy.entities.size()), std::nullopt},
                          {std::to_string(component_count), std::nullopt},
                          {std::to_string(prefab.references.size()), std::nullopt}};

            items.push_back(std::move(item));
        });

    return items;
}

} // namespace omega_editor
