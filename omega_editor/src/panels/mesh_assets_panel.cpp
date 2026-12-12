#include <omega_editor/panels/mesh_assets_panel.hpp>

#include <omega_editor/assets/mesh_thumbnail_cache.hpp>
#include <omega_editor/ui/fonts.hpp>
#include <omega_editor/widgets/inspector.hpp>

#include <omega/mesh/gpu_mesh_system.hpp>
#include <omega/mesh/mesh_system.hpp>

#include <imgui.h>

#include <string>
#include <variant>

namespace omega_editor
{

MeshAssetsPanel::MeshAssetsPanel(const omega::MeshSystem& meshes, const omega::GpuMeshSystem& gpu_meshes,
                                 EditorSelection& selection)
    : m_meshes(meshes), m_gpu_meshes(gpu_meshes), m_selection(selection)
{
}

const char* MeshAssetsPanel::title() const
{
    return "Meshes";
}

void MeshAssetsPanel::set_thumbnail_cache(MeshThumbnailCache& cache)
{
    m_thumbnails = &cache;
}

std::optional<ImTextureID> MeshAssetsPanel::get_thumbnail(omega::MeshHandle handle, bool priority)
{
    if (!m_thumbnails)
        return std::nullopt;

    return m_thumbnails->get_thumbnail(handle, priority);
}

bool MeshAssetsPanel::select(omega::MeshHandle handle)
{
    if (!m_meshes.get(handle))
        return false;

    m_resident_only = false;

    m_selection.set(handle);

    return true;
}

void MeshAssetsPanel::render()
{
    ImGui::PushID(this);

    render_overview();

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    render_toolbar();

    const auto items = collect_assets();

    std::optional<widgets::AssetBrowserKey> selection;

    if (const auto* mesh = std::get_if<omega::MeshHandle>(&m_selection.get()))
    {
        if (m_meshes.get(*mesh))
        {
            selection = widgets::asset_browser_key(*mesh);
        }
    }

    const auto result = m_browser.render(items, {"Vertices", "Indices", "Layout", "GPU State"}, selection,
                                         [this](const widgets::AssetBrowserKey& key)
                                         {
                                             const omega::MeshHandle mesh{key.index, key.generation};

                                             return get_thumbnail(mesh);
                                         });

    if (result && result != selection)
    {
        const omega::MeshHandle mesh{result->index, result->generation};

        if (m_meshes.get(mesh))
            m_selection.set(mesh);
    }

    ImGui::PopID();
}

void MeshAssetsPanel::render_overview()
{
    if (widgets::begin_overview("MeshOverview"))
    {
        widgets::overview_column(0, "Mesh Assets");

        {
            const Fonts::ScopedFont font(Fonts::semibold());

            ImGui::Text("%u", m_meshes.mesh_count());
        }

        ImGui::TextDisabled("%u vertex layouts", m_meshes.layout_group_count());

        widgets::overview_column(1, "GPU Resident");

        {
            const Fonts::ScopedFont font(Fonts::semibold());

            ImGui::Text("%u", m_gpu_meshes.resident_mesh_count());
        }

        ImGui::TextDisabled("%u GPU layout groups", m_gpu_meshes.layout_group_count());

        ImGui::EndTable();
    }
}

void MeshAssetsPanel::render_toolbar()
{
    m_browser.render_toolbar();

    ImGui::SameLine();

    ImGui::Checkbox("Resident Only", &m_resident_only);
}

std::vector<widgets::AssetBrowserItem> MeshAssetsPanel::collect_assets() const
{
    std::vector<widgets::AssetBrowserItem> items;

    items.reserve(m_meshes.mesh_count());

    m_meshes.for_each(
        [&](omega::MeshHandle handle, const omega::MeshData& mesh)
        {
            const bool resident = m_gpu_meshes.is_resident(handle);

            const bool pending = m_gpu_meshes.is_pending(handle);

            const char* state = "Non-resident";

            ImVec4 status_color = ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled);

            if (pending)
            {
                state = "Pending";

                status_color = ImGui::GetStyleColorVec4(ImGuiCol_PlotHistogram);
            }
            else if (resident)
            {
                state = "Resident";

                status_color = widgets::status_valid_color;
            }

            widgets::AssetBrowserItem item{};

            item.key = widgets::asset_browser_key(handle);

            item.name = "Mesh " + std::to_string(handle.index);

            item.subtitle = std::to_string(mesh.vertex_count) + " vertices";

            item.detail = std::to_string(mesh.index_count) + " indices | Layout " + std::to_string(mesh.layout.value);

            item.status_color = status_color;

            item.preview_aspect = 1.0f;

            item.visible = !m_resident_only || resident;

            item.cells = {{std::to_string(mesh.vertex_count), std::nullopt},
                          {std::to_string(mesh.index_count), std::nullopt},
                          {std::to_string(mesh.layout.value), std::nullopt},
                          {state, status_color}};

            items.push_back(std::move(item));
        });

    return items;
}

} // namespace omega_editor