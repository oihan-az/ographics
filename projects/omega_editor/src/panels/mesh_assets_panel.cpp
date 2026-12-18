#include <omega_graphics/assets/graphics_asset_system.hpp>
#include <omega_editor/panels/mesh_assets_panel.hpp>
#include <omega_editor/widgets/mesh_drag_drop.hpp>

#include <omega_editor/assets/rendered_thumbnail_cache.hpp>
#include <omega_editor/ui/fonts.hpp>
#include <omega_editor/widgets/inspector.hpp>

#include <omega_graphics/rendering/asset_consumer.hpp>
#include <omega_editor/rendering/asset_consumer.hpp>
#include <omega_editor/widgets/asset_status.hpp>
#include <omega_editor/widgets/asset_toolbar.hpp>

#include <imgui.h>

#include <string>
#include <variant>

namespace omega_editor
{

MeshAssetsPanel::MeshAssetsPanel(const omega::GraphicsAssetSystem& assets, EditorSelection& selection,
                                 omega::importing::AssetFileImporter& importer)
    : AssetImportPanel(importer), m_assets(assets), m_selection(selection)
{
}

const char* MeshAssetsPanel::title() const
{
    return "Meshes";
}

void MeshAssetsPanel::set_thumbnail_cache(RenderedThumbnailCache& cache)
{
    m_thumbnails = &cache;
}

std::optional<ImTextureID> MeshAssetsPanel::get_thumbnail(omega::MeshHandle handle, bool priority)
{
    if (!m_thumbnails)
        return std::nullopt;

    return m_thumbnails->get_thumbnail(widgets::asset_browser_key(handle), priority);
}

bool MeshAssetsPanel::select(omega::MeshHandle handle)
{
    if (!m_assets.metadata(handle))
        return false;

    m_filter = widgets::AssetFilter::All;

    m_browser.clear_search();

    m_selection.select_asset(handle);

    return true;
}

void MeshAssetsPanel::render()
{
    ImGui::PushID(this);

    render_toolbar();

    widgets::asset_info_button(
        [this]()
        {
            render_overview();

            ImGui::Separator();

            render_import_hint();
        });

    const auto items = collect_assets();

    std::optional<widgets::AssetBrowserKey> selection;

    if (const auto mesh = m_selection.asset<omega::MeshHandle>())
    {
        if (m_assets.metadata(*mesh))
        {
            selection = widgets::asset_browser_key(*mesh);
        }
    }

    const auto result = m_browser.render(
        items, {"Vertices", "Indices", "Scene", "GPU", "CPU", "Preview", "References"}, selection,

        [this](const widgets::AssetBrowserKey& key)
        {
            const omega::MeshHandle mesh{key.index, key.generation};

            return get_thumbnail(mesh);
        },

        [](const widgets::AssetBrowserKey& key)
        {
            const omega::MeshHandle mesh{key.index, key.generation};

            widgets::begin_mesh_drag(mesh);
        });

    if (const auto authored = m_browser.take_authored_asset())
        select(omega::MeshHandle{authored->index, authored->generation});
    else if (result && result != selection)
    {
        const omega::MeshHandle mesh{result->index, result->generation};

        if (m_assets.metadata(mesh))
            m_selection.select_asset(mesh);
    }

    ImGui::PopID();
}

void MeshAssetsPanel::render_overview()
{
    size_t count = 0;
    size_t resident = 0;

    m_assets.for_each_mesh(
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

void MeshAssetsPanel::render_toolbar()
{
    m_browser.render_toolbar();

    widgets::asset_toolbar_same_line(widgets::asset_filter_width);

    widgets::edit_asset_filter(m_filter);
}

std::vector<widgets::AssetBrowserItem> MeshAssetsPanel::collect_assets() const
{
    std::vector<widgets::AssetBrowserItem> items;

    m_assets.for_each_mesh(
        [&](omega::MeshHandle handle, const omega::AssetInfo& info, const omega::MeshMetadata& mesh)
        {
            const bool resident = info.gpu_resident;
            const auto scene = m_assets.consumer_usage(handle, typeid(omega::DefaultAssetConsumer));
            const auto editor = m_assets.consumer_usage(handle, typeid(omega_editor::AssetConsumer));
            const auto streaming = m_assets.streaming_info(handle);

            widgets::AssetBrowserItem item{};

            item.key = widgets::asset_browser_key(handle);

            item.name = info.options.name.empty() ? "Mesh " + std::to_string(handle.index) : info.options.name;

            item.subtitle = std::to_string(mesh.vertex_count) + " vertices";

            item.detail = std::to_string(mesh.index_count) + " indices | " + std::to_string(info.references) + " refs";

            item.preview_aspect = 1.0f;

            item.status_color = widgets::acquisition_color(scene.gpu);

            item.visible = widgets::matches_asset_filter(m_filter, info, scene);

            item.cells = {{std::to_string(mesh.vertex_count)},

                          {std::to_string(mesh.index_count)},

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
