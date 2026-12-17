#include <omega_editor/panels/material_assets_panel.hpp>
#include <omega_editor/material_editor/material_editor_registry.hpp>

#include <omega_editor/assets/rendered_thumbnail_cache.hpp>
#include <omega_editor/assets/texture_thumbnail_cache.hpp>
#include <omega_editor/widgets/inspector.hpp>
#include <omega_editor/ui/semantic_colors.hpp>

#include <omega/rendering/asset_consumer.hpp>
#include <omega_editor/rendering/asset_consumer.hpp>
#include <omega_editor/widgets/asset_status.hpp>
#include <omega_editor/widgets/asset_toolbar.hpp>

#include <imgui.h>
#include <omega_editor/widgets/icon_button.hpp>
#include <omega_editor/widgets/icon_menu.hpp>
#include <exception>
#include <algorithm>

#include <variant>

namespace omega_editor
{

MaterialAssetsPanel::MaterialAssetsPanel(const omega::GraphicsAssetSystem& materials,
                                         const MaterialEditorRegistry& editors, EditorSelection& selection)
    : m_materials(materials), m_editors(editors), m_selection(selection)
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

    size_t registered_count = 0;
    size_t referenced_count = 0;

    for (const MaterialEditor& editor : m_editors.editors())
    {
        editor.enumerate(
            m_materials,
            [&](const MaterialAssetInfo& info)
            {
                const omega::AssetId id{info.key.type, info.key.index, info.key.generation};

                const auto* asset_info = m_materials.inspect(id);
                if (!asset_info)
                    return;

                const auto scene = m_materials.consumer_usage(id, typeid(omega::DefaultAssetConsumer));
                const auto editor_usage = m_materials.consumer_usage(id, typeid(omega_editor::AssetConsumer));

                ++registered_count;

                if (info.referenced)
                    ++referenced_count;

                const ImVec4 color =
                    info.referenced ? semantic_colors::success : ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled);

                widgets::AssetBrowserItem item{};

                item.key = info.key;

                item.subtitle = editor.name;
                item.detail = std::to_string(info.references) + " refs";

                item.name = asset_info->options.name.empty() ? "Material " + std::to_string(info.key.index)
                                                             : asset_info->options.name;

                item.status_color = widgets::acquisition_color(scene.gpu);
                if (info.preview)
                {
                    item.preview_color = info.preview->color;

                    if (info.preview->texture.is_valid())
                        item.preview_texture = widgets::asset_browser_key(info.preview->texture);
                }

                item.visible = widgets::matches_asset_filter(m_filter, *asset_info, scene);

                item.cells = {{editor.name},

                              {widgets::acquisition_state(scene.gpu), widgets::acquisition_color(scene.gpu)},

                              {editor_usage.was_requested() ? "Yes" : "No"},

                              {std::to_string(asset_info->references)}};

                items.push_back(std::move(item));
            });
    }

    m_browser.render_toolbar();
    if (!m_create.empty())
    {
        widgets::asset_toolbar_same_line(ImGui::GetFrameHeight());
        if (widgets::icon_button("##CreateMaterial", icons::draw_plus, "Create material"))
            ImGui::OpenPopup("CreateMaterial");
        if (ImGui::BeginPopup("CreateMaterial"))
        {
            for (const auto& [name, create] : m_create)
                if (widgets::icon_menu_item(name.c_str(), icons::draw_plus))
                {
                    try
                    {
                        select(create());
                    }
                    catch (const std::exception& error)
                    {
                        m_create_error = error.what();
                    }
                }
            ImGui::EndPopup();
        }
        if (!m_create_error.empty())
            ImGui::OpenPopup("Material Creation Failed");
        if (ImGui::BeginPopupModal("Material Creation Failed", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
        {
            ImGui::TextWrapped("%s", m_create_error.c_str());
            if (ImGui::Button("OK"))
            {
                m_create_error.clear();
                ImGui::CloseCurrentPopup();
            }
            ImGui::EndPopup();
        }
    }

    widgets::asset_toolbar_same_line(widgets::asset_filter_width);

    widgets::edit_asset_filter(m_filter, false);

    widgets::asset_info_button([this, registered_count, referenced_count]()
                               { render_overview(registered_count, referenced_count); });

    std::optional<widgets::AssetBrowserKey> selection;

    if (const auto* material = std::get_if<MaterialSelection>(&m_selection.get()))
    {
        selection = material->key;
    }

    const auto result = m_browser.render(
        items, {"Type", "Scene", "Preview", "References"}, selection,

        [this](const widgets::AssetBrowserKey& key) { return get_thumbnail(key); },

        [this](const widgets::AssetBrowserKey& key) { m_editors.begin_drag(key); });

    if (result && result != selection)
    {
        if (std::none_of(items.begin(), items.end(), [&](const auto& item) { return item.key == *result; }))
            select(*result);
        else
            m_selection.set(MaterialSelection{*result});
    }

    ImGui::PopID();
}

bool MaterialAssetsPanel::select(const widgets::AssetBrowserKey& key)
{
    const MaterialEditor* editor = m_editors.find(key);

    if (!editor || !editor->has(key, m_materials))
        return false;

    m_filter = widgets::AssetFilter::All;

    m_browser.clear_search();

    m_selection.set(MaterialSelection{key});

    return true;
}

void MaterialAssetsPanel::set_thumbnail_cache(RenderedThumbnailCache& cache)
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
    ImGui::TextUnformatted("Material Statistics");

    ImGui::Separator();

    ImGui::Text("Registered: %zu", loaded);
    ImGui::Text("Referenced: %zu", active);
    ImGui::Text("Unreferenced: %zu", loaded - active);
}

} // namespace omega_editor
