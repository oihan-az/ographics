#include <array>
#include <omega_graphics/assets/graphics_asset_system.hpp>
#include <omega_editor/panels/texture_assets_panel.hpp>

#include <omega_editor/assets/texture_thumbnail_cache.hpp>
#include <omega_editor/widgets/asset_thumbnail.hpp>
#include <omega_editor/widgets/texture_drag_drop.hpp>

#include <omega_graphics/rendering/asset_consumer.hpp>
#include <omega_editor/rendering/asset_consumer.hpp>
#include <omega_editor/widgets/asset_status.hpp>
#include <omega_editor/widgets/asset_toolbar.hpp>

#include <imgui.h>

#include <algorithm>
#include <cstdio>
#include <utility>

namespace omega_editor
{

TextureAssetsPanel::TextureAssetsPanel(const omega::GraphicsAssetSystem& assets, EditorSelection& selection,
                                       omega::importing::AssetFileImporter& importer)
    : AssetImportPanel(importer), m_assets(assets), m_selection(selection)
{
}

const char* TextureAssetsPanel::title() const
{
    return "Textures";
}

void TextureAssetsPanel::render()
{
    ImGui::PushID(this);

    // Interpret the current editor selection
    omega::TextureHandle selected;

    if (const auto texture = m_selection.asset<omega::TextureHandle>())
    {
        selected = *texture;
    }

    if (selected != m_last_selected)
    {
        m_last_selected = selected;
        m_preview_layer = 0;
    }

    render_toolbar(selected);

    widgets::asset_info_button(
        [this]()
        {
            render_overview();

            ImGui::Separator();

            render_import_hint();
        });

    // Convert the selected texture to a browser key
    std::optional<widgets::AssetBrowserKey> selection;

    if (selected.is_valid())
        selection = widgets::asset_browser_key(selected);

    const auto items = collect_assets();

    const auto result = m_browser.render(
        items, {"Dimensions", "Mips", "Scene", "GPU", "CPU", "Preview", "References"}, selection,

        [this, selected](const widgets::AssetBrowserKey& key)
        {
            const omega::TextureHandle handle{key.index, key.generation};

            const uint32_t layer = handle == selected ? static_cast<uint32_t>(m_preview_layer) : 0u;

            return get_thumbnail(handle, layer);
        },

        [](const widgets::AssetBrowserKey& key)
        { widgets::begin_texture_drag(omega::TextureHandle{key.index, key.generation}); });

    // Apply the browser interaction
    if (const auto authored = m_browser.take_authored_asset())
        select(omega::TextureHandle{authored->index, authored->generation});
    else if (result && result != selection)
    {
        const omega::TextureHandle handle{result->index, result->generation};

        m_selection.select_asset(handle);

        m_last_selected = handle;
        m_preview_layer = 0;
    }

    ImGui::PopID();
}

void TextureAssetsPanel::render_overview()
{
    size_t count = 0;
    size_t resident = 0;
    size_t pending = 0;

    m_assets.for_each_texture(
        [&](auto, const omega::AssetInfo& info, const auto&)
        {
            ++count;

            if (info.gpu_resident)
            {
                ++resident;
            }
            else if (info.gpu_job == omega::AssetJobState::Queued || info.gpu_job == omega::AssetJobState::Uploading)
            {
                ++pending;
            }
        });

    ImGui::TextUnformatted("Texture Statistics");

    ImGui::Separator();

    ImGui::Text("Registered: %zu", count);
    ImGui::Text("GPU Resident: %zu", resident);
    ImGui::Text("Pending: %zu", pending);
    ImGui::Text("Other: %zu", count - resident - pending);
}

void TextureAssetsPanel::render_toolbar(omega::TextureHandle selected)
{
    m_browser.render_toolbar();

    widgets::asset_toolbar_same_line(widgets::asset_filter_width);

    widgets::edit_asset_filter(m_filter);

    // Array texture preview layer
    const auto* data = m_assets.metadata(selected);

    if (!data || data->array_layers <= 1)
        return;

    constexpr float layer_width = 140.0f;

    const int max_layer = static_cast<int>(data->array_layers - 1);

    m_preview_layer = std::clamp(m_preview_layer, 0, max_layer);

    widgets::asset_toolbar_same_line(layer_width);

    ImGui::SetNextItemWidth(layer_width);

    ImGui::SliderInt("##Layer", &m_preview_layer, 0, max_layer, "Layer %d");

    ImGui::SetItemTooltip("Texture array preview layer");
}

void TextureAssetsPanel::set_thumbnail_cache(TextureThumbnailCache& thumbnails)
{
    m_thumbnails = &thumbnails;
}

bool TextureAssetsPanel::select(omega::TextureHandle handle)
{
    if (!m_assets.metadata(handle))
        return false;

    m_filter = widgets::AssetFilter::All;

    m_browser.clear_search();

    m_selection.select_asset(handle);

    return true;
}

std::optional<ImTextureID> TextureAssetsPanel::get_thumbnail(omega::TextureHandle handle, uint32_t array_layer)
{
    if (!m_thumbnails)
        return std::nullopt;

    return m_thumbnails->get_thumbnail(handle, array_layer);
}

std::vector<widgets::AssetBrowserItem> TextureAssetsPanel::collect_assets() const
{
    std::vector<widgets::AssetBrowserItem> items;

    m_assets.for_each_texture(
        [&](omega::TextureHandle handle, const omega::AssetInfo& info, const omega::TextureMetadata& asset)
        {
            const auto references = info.references;
            const bool pinned = info.options.policy == omega::ResidencyPolicy::Pinned;
            const auto scene = m_assets.consumer_usage(handle, typeid(omega::DefaultAssetConsumer));
            const auto editor = m_assets.consumer_usage(handle, typeid(omega_editor::AssetConsumer));
            const auto streaming = m_assets.streaming_info(handle);

            std::string dimensions = std::to_string(asset.width) + " x " + std::to_string(asset.height);

            if (asset.depth > 1)
                dimensions += " x " + std::to_string(asset.depth);

            widgets::AssetBrowserItem item{};

            item.key = widgets::asset_browser_key(handle);

            item.name = info.options.name.empty() ? "Texture " + std::to_string(handle.index) : info.options.name;
            item.subtitle = dimensions;

            item.detail = std::to_string(references) + " refs";

            if (pinned)
                item.detail += " | Pinned";

            item.preview_aspect = static_cast<float>(asset.width) / static_cast<float>(std::max(1u, asset.height));

            item.status_color = widgets::acquisition_color(scene.gpu);

            item.visible = widgets::matches_asset_filter(m_filter, info, scene);

            item.cells = {{dimensions},

                          {std::to_string(asset.mip_levels)},

                          {widgets::acquisition_state(scene.gpu), widgets::acquisition_color(scene.gpu)},

                          {widgets::gpu_asset_status(info, streaming), widgets::gpu_asset_color(info)},

                          {widgets::cpu_asset_state(info)},

                          {editor.was_requested() ? "Yes" : "No"},

                          {std::to_string(info.references)}};

            items.push_back(std::move(item));
        });

    return items;
}

} // namespace omega_editor
