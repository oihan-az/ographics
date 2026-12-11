#include <omega_editor/panels/material_assets_panel.hpp>
#include <omega_editor/material_editor/material_editor_registry.hpp>

#include <omega_editor/assets/material_thumbnail_cache.hpp>
#include <omega_editor/assets/texture_thumbnail_cache.hpp>
#include <omega_editor/widgets/inspector.hpp>

#include <imgui.h>

#include <variant>

namespace omega_editor
{

MaterialAssetsPanel::MaterialAssetsPanel(const omega::MaterialSystem& materials,
                                         const omega::MaterialUsageSystem& usage, const MaterialEditorRegistry& editors,
                                         EditorSelection& selection)
    : m_materials(materials), m_usage(usage), m_editors(editors), m_selection(selection)
{
}

const char* MaterialAssetsPanel::title() const
{
    return "Materials";
}

void MaterialAssetsPanel::render()
{
    ImGui::PushID(this);

    std::vector<widgets::AssetBrowserItem> items;

    size_t loaded_count = 0;
    size_t active_count = 0;

    for (const MaterialEditor& editor : m_editors.editors())
    {
        editor.enumerate(m_materials, m_usage,
            [&](const MaterialAssetInfo& info)
            {
                ++loaded_count;

                if (info.active)
                    ++active_count;

                const ImVec4 color = info.active ? widgets::status_valid_color
                                                 : ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled);

                widgets::AssetBrowserItem item{};

                item.key = info.key;

                item.name = "Material " + std::to_string(info.key.index);
                item.subtitle = editor.name;
                item.detail = std::to_string(info.root_references) + " root refs";

                item.status_color = color;
                if (info.preview)
                {
                    item.preview_color = info.preview->color;

                    if (info.preview->texture.is_valid())
                        item.preview_texture = widgets::asset_browser_key(info.preview->texture);
                }

                item.visible = !m_active_only || info.active;

                item.cells = {{editor.name},
                              {info.active ? "Active" : "Inactive", color},
                              {std::to_string(info.root_references)}};

                items.push_back(std::move(item));
            });
    }

    render_overview(loaded_count, active_count);

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    m_browser.render_toolbar();

    ImGui::SameLine();
    ImGui::Checkbox("Active Only", &m_active_only);

    ImGui::Spacing();

    std::optional<widgets::AssetBrowserKey> selection;

    if (const auto* material = std::get_if<MaterialSelection>(&m_selection.get()))
    {
        selection = material->key;
    }

    const auto result = m_browser.render(
        items, {"Type", "State", "Root References"}, selection,

        [this](const widgets::AssetBrowserKey& key) { return get_thumbnail(key); },

        [this](const widgets::AssetBrowserKey& key) { m_editors.begin_drag(key); });

    if (result && result != selection)
        m_selection.set(MaterialSelection{*result});

    ImGui::PopID();
}

bool MaterialAssetsPanel::select(const widgets::AssetBrowserKey& key)
{
    const MaterialEditor* editor = m_editors.find(key);

    if (!editor || !editor->has(key, m_materials))
        return false;

    m_active_only = false;

    m_selection.set(MaterialSelection{key});

    return true;
}

void MaterialAssetsPanel::set_thumbnail_cache(MaterialThumbnailCache& cache)
{
    m_thumbnail_cache = &cache;
}

void MaterialAssetsPanel::set_texture_thumbnail_cache(TextureThumbnailCache& cache)
{
    m_texture_thumbnail_cache = &cache;
}

std::optional<ImTextureID> MaterialAssetsPanel::get_thumbnail(const widgets::AssetBrowserKey& key, bool priority)
{
    // Texture thumbnail used by a material preview
    if (key.type == typeid(omega::TextureHandle))
    {
        if (!m_texture_thumbnail_cache)
            return std::nullopt;

        const omega::TextureHandle handle{key.index, key.generation};
        return m_texture_thumbnail_cache->get_thumbnail(handle);
    }

    // Rendered material thumbnail
    if (m_thumbnail_cache)
        return m_thumbnail_cache->get_thumbnail(key, priority);

    return std::nullopt;
}

void MaterialAssetsPanel::render_overview(size_t loaded, size_t active)
{
    if (widgets::begin_overview("MaterialOverview", 3))
    {
        widgets::overview_column(0, "Loaded Materials");
        ImGui::Text("%zu", loaded);

        widgets::overview_column(1, "Active");
        ImGui::TextColored(ImVec4(0.40f, 0.85f, 0.50f, 1.0f), "%zu", active);

        widgets::overview_column(2, "Inactive");
        ImGui::Text("%zu", loaded - active);

        ImGui::EndTable();
    }
}

} // namespace omega_editor