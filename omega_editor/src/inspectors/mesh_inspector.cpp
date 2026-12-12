#include <omega_editor/inspectors/mesh_inspector.hpp>

#include <omega_editor/assets/mesh_thumbnail_cache.hpp>
#include <omega_editor/ui/fonts.hpp>
#include <omega_editor/widgets/asset_reference.hpp>
#include <omega_editor/widgets/inspector.hpp>

#include <omega/mesh/gpu_mesh_system.hpp>
#include <omega/mesh/mesh_system.hpp>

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

MeshInspector::MeshInspector(const omega::MeshSystem& meshes, const omega::GpuMeshSystem& gpu_meshes)
    : m_meshes(meshes), m_gpu_meshes(gpu_meshes)
{
}

void MeshInspector::set_thumbnail_cache(MeshThumbnailCache& cache)
{
    m_thumbnails = &cache;
}

void MeshInspector::render(omega::MeshHandle handle)
{
    const auto* mesh = m_meshes.get(handle);

    if (!mesh)
    {
        ImGui::TextDisabled("Mesh unavailable.");
        return;
    }

    ImGui::PushID(this);
    ImGui::PushID(static_cast<int>(handle.index));
    ImGui::PushID(static_cast<int>(handle.generation));

    const auto* layout = m_meshes.vertex_layout(mesh->layout);

    const bool resident = m_gpu_meshes.is_resident(handle);

    const bool pending = m_gpu_meshes.is_pending(handle);

    // Asset identity
    {
        const Fonts::ScopedFont font(Fonts::semibold());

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
            thumbnail = m_thumbnails->get_thumbnail(handle, true);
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

        ImGui::TextUnformatted(mesh->is_indexed() ? "Yes" : "No");

        widgets::property("Vertex Layout");

        ImGui::Text("%u", mesh->layout.value);

        if (layout)
        {
            widgets::property("Vertex Streams");

            ImGui::Text("%zu", layout->desc.bindings.size());
        }

        ImGui::EndTable();
    }

    ImGui::Spacing();

    // Storage
    ImGui::SeparatorText("Storage");

    if (widgets::begin_properties("MeshStorage"))
    {
        if (layout)
        {
            uint64_t vertex_bytes = 0;

            for (const auto& binding : layout->desc.bindings)
            {
                vertex_bytes += uint64_t(binding.stride) * mesh->vertex_count;
            }

            widgets::property("Vertex Data");

            memory_text(vertex_bytes);

            widgets::property("Index Data");

            memory_text(uint64_t(mesh->index_count) * sizeof(uint32_t));

            widgets::property("Total Geometry");

            memory_text(vertex_bytes + uint64_t(mesh->index_count) * sizeof(uint32_t));
        }

        widgets::property("CPU Page");

        ImGui::Text("%u", mesh->allocation.page_index);

        ImGui::EndTable();
    }

    ImGui::Spacing();

    // GPU residency
    ImGui::SeparatorText("GPU Residency");

    if (widgets::begin_properties("MeshGpuResidency"))
    {
        widgets::property("State");

        if (pending)
        {
            ImGui::TextColored(ImGui::GetStyleColorVec4(ImGuiCol_PlotHistogram), "Pending");
        }
        else if (resident)
        {
            ImGui::TextColored(widgets::status_valid_color, "Resident");
        }
        else
        {
            ImGui::TextDisabled("Non-resident");
        }

        if (const auto* gpu_mesh = m_gpu_meshes.get(handle))
        {
            widgets::property("GPU Layout");

            ImGui::Text("%u", gpu_mesh->layout.value);

            widgets::property("GPU Page");

            ImGui::Text("%u", gpu_mesh->allocation.page_index);
        }

        ImGui::EndTable();
    }

    ImGui::Spacing();

    // Resource identity
    ImGui::SeparatorText("Resource");

    if (widgets::begin_properties("MeshResource"))
    {
        widgets::property("Index");

        ImGui::Text("%u", handle.index);

        widgets::property("Generation");

        ImGui::Text("%u", handle.generation);

        ImGui::EndTable();
    }

    ImGui::PopID();
    ImGui::PopID();
    ImGui::PopID();
}

} // namespace omega_editor