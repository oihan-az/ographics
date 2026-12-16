#ifndef OMEGA_EDITOR_MESH_DRAG_DROP_HPP
#define OMEGA_EDITOR_MESH_DRAG_DROP_HPP

#include <omega/graphics/assets/graphics_asset_system.hpp>

#include <imgui.h>

#include <cstdint>
#include <cstring>
#include <optional>

namespace omega_editor::widgets
{

inline constexpr const char* mesh_payload_type = "OMEGA_MESH";

struct MeshDragPayload
{
    uint32_t index;
    uint32_t generation;
};

inline void begin_mesh_drag(omega::MeshHandle handle)
{
    if (!handle.is_valid())
        return;

    if (!ImGui::BeginDragDropSource())
        return;

    const MeshDragPayload payload{handle.index, handle.generation};

    ImGui::SetDragDropPayload(mesh_payload_type, &payload, sizeof(payload));

    ImGui::Text("Mesh %u", handle.index);

    ImGui::EndDragDropSource();
}

inline std::optional<omega::MeshHandle> accept_mesh_drop(const omega::GraphicsAssetSystem& assets,
                                                         const ogfx::VertexInputStateDesc* required_layout = nullptr)
{
    if (!ImGui::BeginDragDropTarget())
        return std::nullopt;

    std::optional<omega::MeshHandle> result;

    const ImGuiPayload* payload = ImGui::GetDragDropPayload();

    if (payload && payload->IsDataType(mesh_payload_type) && payload->DataSize == sizeof(MeshDragPayload))
    {
        MeshDragPayload data{};

        std::memcpy(&data, payload->Data, sizeof(data));

        const omega::MeshHandle handle{data.index, data.generation};

        const auto* mesh = assets.metadata(handle);

        if (mesh && (!required_layout || omega::same_layout(mesh->vertex_input, *required_layout)))
        {
            const ImGuiPayload* accepted = ImGui::AcceptDragDropPayload(mesh_payload_type);

            if (accepted && accepted->IsDelivery())
                result = handle;
        }
    }

    ImGui::EndDragDropTarget();

    return result;
}

} // namespace omega_editor::widgets

#endif // OMEGA_EDITOR_MESH_DRAG_DROP_HPP
