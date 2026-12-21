#include <omega/engine/engine.hpp>
#include <omega_graphics/assets/graphics_asset_system.hpp>
#include <omega_editor/panels/asset_browser_panel.hpp>

#include <omega_editor/assets/rendered_thumbnail_cache.hpp>

#include <omega_graphics/rendering/asset_consumer.hpp>
#include <omega_editor/rendering/asset_consumer.hpp>
#include <omega_editor/widgets/asset_status.hpp>

#include <imgui.h>

#include <string>

namespace omega_editor
{

void AssetBrowserPanel::collect_meshes(Items& items) const
{

    m_engine.graphics().assets().for_each_mesh(
        [&](omega::MeshHandle handle, const omega::AssetInfo& info, const omega::MeshMetadata&)
        {
            const auto key = widgets::asset_browser_key(handle);
            if (!in_folder(key))
                return;
            if (!matches_filter(key, info))
                return;

            widgets::AssetBrowserItem item{};
            item.key = key;
            item.name = info.options.name.empty() ? "Mesh " + std::to_string(handle.index) : info.options.name;
            items.push_back(std::move(item));
        });
}

void AssetBrowserPanel::describe_mesh(widgets::AssetBrowserItem& item, bool columns) const
{
    const omega::MeshHandle handle{item.key.index, item.key.generation};
    const auto& assets = m_engine.graphics().assets();
    const auto* asset_info = assets.inspect(handle);
    const auto* metadata = assets.metadata(handle);
    if (!asset_info || !metadata)
        return;

    const auto& info = *asset_info;
    const auto& mesh = *metadata;

    const auto scene = assets.consumer_usage(handle, typeid(omega::DefaultAssetConsumer));

    item.subtitle = std::to_string(mesh.vertex_count) + " vertices";

    item.detail = std::to_string(mesh.index_count) + " indices | " + std::to_string(info.references) + " refs";

    item.preview_aspect = 1.0f;

    item.status_color = widgets::acquisition_color(scene.gpu);

    if (!columns)
        return;
    const auto editor = assets.consumer_usage(handle, typeid(omega_editor::AssetConsumer));
    const auto streaming = info.gpu_resident ? std::nullopt : assets.streaming_info(handle);
    item.cells = {{std::to_string(mesh.vertex_count)},

                  {std::to_string(mesh.index_count)},

                  {widgets::acquisition_state(scene.gpu), widgets::acquisition_color(scene.gpu)},

                  {widgets::gpu_asset_status(info, streaming), widgets::gpu_asset_color(info)},

                  {widgets::cpu_asset_state(info)},

                  {editor.was_requested() ? "Yes" : "No"},

                  {std::to_string(info.references)}};
}

void AssetBrowserPanel::render_mesh_overview()
{
    size_t count = 0;
    size_t resident = 0;

    m_engine.graphics().assets().for_each_mesh(
        [&](auto, const omega::AssetInfo& info, const auto&)
        {
            ++count;

            if (info.gpu_resident)
                ++resident;
        });

    ImGui::TextUnformatted("Mesh Statistics");

    ImGui::Separator();

    ImGui::Text("Registered: %zu", count);
    ImGui::Text("GPU Resident: %zu", resident);
    ImGui::Text("Non-resident: %zu", count - resident);
}

std::optional<ImTextureID> AssetBrowserPanel::mesh_thumbnail(omega::MeshHandle handle, bool priority)
{
    if (!m_rendered)
        return std::nullopt;

    return m_rendered->get_thumbnail(widgets::asset_browser_key(handle), priority);
}

} // namespace omega_editor
