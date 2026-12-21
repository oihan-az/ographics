#include <omega/engine/engine.hpp>
#include <omega_editor/panels/asset_browser_panel.hpp>
#include <omega_editor/material_editor/material_editor_registry.hpp>

#include <omega_editor/assets/rendered_thumbnail_cache.hpp>
#include <omega_editor/assets/texture_thumbnail_cache.hpp>

#include <omega_graphics/rendering/asset_consumer.hpp>
#include <omega_editor/rendering/asset_consumer.hpp>
#include <omega_editor/widgets/asset_status.hpp>

#include <imgui.h>

namespace omega_editor
{

void AssetBrowserPanel::collect_materials(Items& items) const
{

    for (const MaterialEditor& editor : m_material_editors.editors())
    {
        editor.enumerate(m_engine.graphics().assets(),
                         [&](const MaterialAssetInfo& info)
                         {
                             const omega::ErasedHandle id{info.key.type, info.key.index, info.key.generation};

                             if (!in_folder(id))
                                 return;
                             const auto* asset_info = m_engine.graphics().assets().inspect(id);
                             if (!asset_info)
                                 return;

                             if (!matches_filter(id, *asset_info))
                                 return;

                             widgets::AssetBrowserItem item{};
                             item.key = id;
                             item.name = asset_info->options.name.empty() ? "Material " + std::to_string(info.key.index)
                                                                          : asset_info->options.name;
                             items.push_back(std::move(item));
                         });
    }
}

void AssetBrowserPanel::describe_material(widgets::AssetBrowserItem& item, bool columns) const
{
    const auto& assets = m_engine.graphics().assets();
    const auto* asset_info = assets.inspect(item.key);
    const auto* editor = m_material_editors.find(item.key);
    if (!asset_info || !editor)
        return;

    const auto scene = assets.consumer_usage(item.key, typeid(omega::DefaultAssetConsumer));

    item.subtitle = editor->name;
    item.detail = std::to_string(asset_info->references) + " refs";

    item.status_color = widgets::acquisition_color(scene.gpu);

    if (!columns)
        return;
    const auto editor_usage = assets.consumer_usage(item.key, typeid(omega_editor::AssetConsumer));
    item.cells = {{editor->name},

                  {widgets::acquisition_state(scene.gpu), widgets::acquisition_color(scene.gpu)},

                  {editor_usage.was_requested() ? "Yes" : "No"},

                  {std::to_string(asset_info->references)}};
}

void AssetBrowserPanel::render_material_overview()
{
    size_t loaded = 0;
    size_t active = 0;
    for (const auto& editor : m_material_editors.editors())
        editor.enumerate(m_engine.graphics().assets(),
                         [&](const MaterialAssetInfo& info)
                         {
                             ++loaded;
                             if (info.referenced)
                                 ++active;
                         });
    ImGui::TextUnformatted("Material Statistics");

    ImGui::Separator();

    ImGui::Text("Registered: %zu", loaded);
    ImGui::Text("Referenced: %zu", active);
    ImGui::Text("Unreferenced: %zu", loaded - active);
}

std::optional<ImTextureID> AssetBrowserPanel::material_thumbnail(const widgets::AssetBrowserKey& key, bool priority)
{
    // Texture thumbnail used by a material preview
    if (key.type == typeid(omega::TextureHandle))
    {
        if (!m_textures)
            return std::nullopt;

        const omega::TextureHandle handle{key.index, key.generation};
        return m_textures->get_thumbnail(handle);
    }

    // Rendered material thumbnail
    if (m_rendered)
        return m_rendered->get_thumbnail(key, priority);

    return std::nullopt;
}

} // namespace omega_editor
