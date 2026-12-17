#include <omega_editor/panels/model_assets_panel.hpp>

#include <omega_editor/assets/rendered_thumbnail_cache.hpp>
#include <omega_editor/widgets/inspector.hpp>
#include <omega_editor/widgets/model_drag_drop.hpp>
#include <omega_editor/widgets/asset_toolbar.hpp>

#include <omega/model/model_system.hpp>

#include <imgui.h>

#include <string>
#include <utility>
#include <variant>

namespace omega_editor
{

ModelAssetsPanel::ModelAssetsPanel(const omega::ModelSystem& models, EditorSelection& selection,
                                   omega::AssetFileImporter& importer)
    : AssetImportPanel(importer), m_models(models), m_selection(selection)
{
}

const char* ModelAssetsPanel::title() const
{
    return "Models";
}

void ModelAssetsPanel::set_thumbnail_cache(RenderedThumbnailCache& cache)
{
    m_thumbnails = &cache;
}

std::optional<ImTextureID> ModelAssetsPanel::get_thumbnail(omega::ModelHandle handle, bool priority)
{
    if (!m_thumbnails || !m_models.is_valid(handle))
        return std::nullopt;

    return m_thumbnails->get_thumbnail(widgets::asset_browser_key(handle), priority);
}

bool ModelAssetsPanel::select(omega::ModelHandle handle)
{
    if (!m_models.is_valid(handle))
        return false;

    m_browser.clear_search();

    m_selection.select_asset(handle);

    return true;
}

void ModelAssetsPanel::render()
{
    ImGui::PushID(this);

    m_browser.render_toolbar();

    widgets::asset_info_button(
        [this]()
        {
            render_overview();

            ImGui::Separator();

            render_import_hint();
        });

    const auto items = collect_assets();

    std::optional<widgets::AssetBrowserKey> selection;

    if (const auto model = m_selection.asset<omega::ModelHandle>())
    {
        if (m_models.is_valid(*model))
            selection = widgets::asset_browser_key(*model);
    }

    const auto result = m_browser.render(
        items,

        {"Nodes", "Meshes", "Primitives"},

        selection,

        [this](const widgets::AssetBrowserKey& key) { return get_thumbnail({key.index, key.generation}); },

        [this](const widgets::AssetBrowserKey& key)
        {
            const omega::ModelHandle handle{key.index, key.generation};

            if (const auto* model = m_models.get(handle))
            {
                widgets::begin_model_drag(handle, *model);
            }
        });

    if (const auto authored = m_browser.take_authored_asset())
        select(omega::ModelHandle{authored->index, authored->generation});
    else if (result && result != selection)
    {
        const omega::ModelHandle handle{result->index, result->generation};

        if (m_models.is_valid(handle))
            m_selection.select_asset(handle);
    }

    ImGui::PopID();
}

void ModelAssetsPanel::render_overview()
{
    size_t model_count = 0;
    size_t primitive_count = 0;

    m_models.for_each(
        [&](omega::ModelHandle, const omega::LoadedModel& model)
        {
            ++model_count;

            primitive_count += model.primitive_count();
        });

    ImGui::TextUnformatted("Model Statistics");

    ImGui::Separator();

    ImGui::Text("Registered: %zu", model_count);
    ImGui::Text("Mesh Primitives: %zu", primitive_count);
}

std::vector<widgets::AssetBrowserItem> ModelAssetsPanel::collect_assets() const
{
    std::vector<widgets::AssetBrowserItem> items;

    m_models.for_each(
        [&](omega::ModelHandle handle, const omega::LoadedModel& model)
        {
            widgets::AssetBrowserItem item{};

            const size_t primitive_count = model.primitive_count();

            item.key = widgets::asset_browser_key(handle);

            item.name = model.name.empty() ? "Model " + std::to_string(handle.index) : model.name;

            item.subtitle = std::to_string(model.meshes.size()) + " meshes";

            item.detail = std::to_string(model.nodes.size()) + " nodes";

            item.status_color = ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled);

            item.preview_aspect = 1.0f;

            item.cells = {{std::to_string(model.nodes.size()), std::nullopt},
                          {std::to_string(model.meshes.size()), std::nullopt},
                          {std::to_string(primitive_count), std::nullopt}};

            items.push_back(std::move(item));
        });

    return items;
}

} // namespace omega_editor
