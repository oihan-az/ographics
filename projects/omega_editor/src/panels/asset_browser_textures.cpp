#include <omega/engine/engine.hpp>
#include <omega_graphics/assets/graphics_asset_system.hpp>
#include <omega_editor/panels/asset_browser_panel.hpp>

#include <omega_editor/assets/texture_thumbnail_cache.hpp>

#include <omega_graphics/rendering/asset_consumer.hpp>
#include <omega_editor/rendering/asset_consumer.hpp>
#include <omega_editor/widgets/asset_status.hpp>
#include <omega_editor/widgets/asset_toolbar.hpp>

#include <imgui.h>

#include <algorithm>
#include <utility>

namespace omega_editor
{

void AssetBrowserPanel::collect_textures(Items& items) const
{

    m_engine.graphics().assets().for_each_texture(
        [&](omega::TextureHandle handle, const omega::AssetInfo& info, const omega::TextureMetadata&)
        {
            const auto key = widgets::asset_browser_key(handle);
            if (!in_folder(key))
                return;
            if (!matches_filter(key, info))
                return;

            widgets::AssetBrowserItem item{};
            item.key = key;
            item.name = info.options.name.empty() ? "Texture " + std::to_string(handle.index) : info.options.name;
            items.push_back(std::move(item));
        });
}

void AssetBrowserPanel::describe_texture(widgets::AssetBrowserItem& item, bool columns) const
{
    const omega::TextureHandle handle{item.key.index, item.key.generation};
    const auto& assets = m_engine.graphics().assets();
    const auto* asset_info = assets.inspect(handle);
    const auto* metadata = assets.metadata(handle);
    if (!asset_info || !metadata)
        return;

    const auto& info = *asset_info;
    const auto& asset = *metadata;

    const auto references = info.references;
    const bool pinned = info.options.policy == omega::ResidencyPolicy::Pinned;
    const auto scene = assets.consumer_usage(handle, typeid(omega::DefaultAssetConsumer));

    std::string dimensions = std::to_string(asset.width) + " x " + std::to_string(asset.height);

    if (asset.depth > 1)
        dimensions += " x " + std::to_string(asset.depth);

    item.subtitle = dimensions;

    item.detail = std::to_string(references) + " refs";

    if (pinned)
        item.detail += " | Pinned";

    item.preview_aspect = static_cast<float>(asset.width) / static_cast<float>(std::max(1u, asset.height));

    item.status_color = widgets::acquisition_color(scene.gpu);

    if (!columns)
        return;
    const auto editor = assets.consumer_usage(handle, typeid(omega_editor::AssetConsumer));
    const auto streaming = info.gpu_resident ? std::nullopt : assets.streaming_info(handle);
    item.cells = {{dimensions},

                  {std::to_string(asset.mip_levels)},

                  {widgets::acquisition_state(scene.gpu), widgets::acquisition_color(scene.gpu)},

                  {widgets::gpu_asset_status(info, streaming), widgets::gpu_asset_color(info)},

                  {widgets::cpu_asset_state(info)},

                  {editor.was_requested() ? "Yes" : "No"},

                  {std::to_string(info.references)}};
}

void AssetBrowserPanel::render_texture_overview()
{
    size_t count = 0;
    size_t resident = 0;
    size_t pending = 0;

    m_engine.graphics().assets().for_each_texture(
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

std::optional<ImTextureID> AssetBrowserPanel::texture_thumbnail(omega::TextureHandle handle, uint32_t array_layer)
{
    if (!m_textures)
        return std::nullopt;

    return m_textures->get_thumbnail(handle, array_layer);
}

void AssetBrowserPanel::render_texture_layer()
{
    const auto selected = m_selection.asset<omega::TextureHandle>().value_or(omega::TextureHandle{});
    if (selected != m_last_texture)
    {
        m_last_texture = selected;
        m_preview_layer = 0;
    }

    // Array texture preview layer
    const auto* data = m_engine.graphics().assets().metadata(selected);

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

} // namespace omega_editor
