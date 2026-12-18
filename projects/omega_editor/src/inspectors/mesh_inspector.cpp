#include <omega_graphics/assets/graphics_asset_system.hpp>
#include <omega_editor/widgets/asset_status.hpp>
#include <omega_editor/inspectors/mesh_inspector.hpp>

#include <omega_editor/assets/rendered_thumbnail_cache.hpp>
#include <omega_editor/ui/fonts.hpp>
#include <omega_editor/widgets/asset_reference.hpp>
#include <omega_editor/widgets/asset_thumbnail.hpp>
#include <omega_editor/widgets/asset_browser.hpp>
#include <omega_editor/widgets/inspector.hpp>
#include <omega_editor/widgets/asset_inspection.hpp>

#include <imgui.h>

#include <algorithm>
#include <cstdint>
#include <optional>

namespace
{

void memory_text(uint64_t bytes)
{
    constexpr double kib = 1024.0;
    constexpr double mib = kib * 1024.0;

    if (bytes >= mib)
    {
        ImGui::Text("%.2f MiB", double(bytes) / mib);
    }
    else if (bytes >= kib)
    {
        ImGui::Text("%.2f KiB", double(bytes) / kib);
    }
    else
    {
        ImGui::Text("%llu B", static_cast<unsigned long long>(bytes));
    }

    ImGui::SetItemTooltip("%llu bytes", static_cast<unsigned long long>(bytes));
}

} // namespace

namespace omega_editor
{

MeshInspector::MeshInspector(omega::GraphicsAssetSystem& assets) : m_assets(assets) {}

void MeshInspector::set_thumbnail_cache(RenderedThumbnailCache& cache)
{
    m_thumbnails = &cache;
}

void MeshInspector::render(omega::MeshHandle handle)
{
    const auto* mesh = m_assets.metadata(handle);

    if (!mesh)
    {
        ImGui::TextDisabled("Mesh unavailable.");
        return;
    }

    ImGui::PushID(this);
    ImGui::PushID(static_cast<int>(handle.index));
    ImGui::PushID(static_cast<int>(handle.generation));

    const auto& info = *m_assets.inspect(handle);

    // Asset identity
    {
        const fonts::ScopedFont font(fonts::semibold());

        ImGui::Text("Mesh %u", handle.index);
    }

    ImGui::TextDisabled("Mesh asset");

    ImGui::Spacing();

    // Preview
    ImGui::SeparatorText("Preview");

    {
        std::optional<ImTextureID> thumbnail;

        if (m_thumbnails)
        {
            thumbnail = m_thumbnails->get_thumbnail(widgets::asset_browser_key(handle), true);
        }

        const float available = ImGui::GetContentRegionAvail().x;

        const float size = std::clamp(available, 1.0f, 256.0f);

        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + std::max(0.0f, available - size) * 0.5f);

        ImGui::Dummy(ImVec2(size, size));

        if (ImGui::IsItemVisible())
        {
            widgets::draw_asset_thumbnail(*ImGui::GetWindowDrawList(), ImGui::GetItemRectMin(), ImGui::GetItemRectMax(),
                                          thumbnail, 1.0f);
        }
    }

    ImGui::Spacing();

    // Geometry
    ImGui::SeparatorText("Geometry");

    if (widgets::begin_properties("MeshGeometry"))
    {
        widgets::property("Vertices");

        ImGui::Text("%u", mesh->vertex_count);

        widgets::property("Indices");

        ImGui::Text("%u", mesh->index_count);

        widgets::property("Indexed");

        ImGui::TextUnformatted(mesh->index_count != 0 ? "Yes" : "No");

        widgets::property("Vertex Streams");
        ImGui::Text("%zu", mesh->vertex_input.bindings.size());

        ImGui::EndTable();
    }

    ImGui::Spacing();

    widgets::inspect_asset(m_assets, omega::ErasedHandle::from(handle));

    ImGui::PopID();
    ImGui::PopID();
    ImGui::PopID();
}

} // namespace omega_editor
