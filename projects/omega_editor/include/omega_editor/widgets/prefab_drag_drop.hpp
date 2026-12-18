#ifndef OMEGA_EDITOR_PREFAB_DRAG_DROP_HPP
#define OMEGA_EDITOR_PREFAB_DRAG_DROP_HPP

#include <omega_scene/prefab/prefab_system.hpp>

#include <imgui.h>

#include <cstdint>
#include <cstring>
#include <optional>

namespace omega_editor::widgets
{

inline constexpr const char* prefab_payload_type = "OMEGA_PREFAB";

struct PrefabDragPayload
{
    uint32_t index;
    uint32_t generation;
};

inline bool is_dragging_prefab()
{
    const auto* payload = ImGui::GetDragDropPayload();

    return payload && payload->IsDataType(prefab_payload_type);
}

inline void begin_prefab_drag(omega::PrefabHandle handle, const omega::PrefabAsset& prefab)
{
    if (!handle.is_valid())
        return;

    if (!ImGui::BeginDragDropSource())
        return;

    const PrefabDragPayload payload{handle.index, handle.generation};

    ImGui::SetDragDropPayload(prefab_payload_type, &payload, sizeof(payload));

    if (prefab.name.empty())
        ImGui::Text("Prefab %u", handle.index);
    else
        ImGui::TextUnformatted(prefab.name.c_str());

    ImGui::TextDisabled("%zu entities", prefab.hierarchy.entities.size());

    ImGui::EndDragDropSource();
}

// Called inside an existing BeginDragDropTarget block
inline std::optional<omega::PrefabHandle> accept_prefab_payload(const omega::PrefabSystem& prefabs)
{
    const auto* payload = ImGui::GetDragDropPayload();

    if (!payload || !payload->IsDataType(prefab_payload_type) || payload->DataSize != sizeof(PrefabDragPayload))
    {
        return std::nullopt;
    }

    PrefabDragPayload data{};

    std::memcpy(&data, payload->Data, sizeof(data));

    const omega::PrefabHandle handle{data.index, data.generation};

    if (!prefabs.is_valid(handle))
        return std::nullopt;

    const auto* accepted = ImGui::AcceptDragDropPayload(prefab_payload_type);

    if (accepted && accepted->IsDelivery())
        return handle;

    return std::nullopt;
}

} // namespace omega_editor::widgets

#endif // OMEGA_EDITOR_PREFAB_DRAG_DROP_HPP
