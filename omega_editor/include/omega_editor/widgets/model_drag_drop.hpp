#ifndef OMEGA_EDITOR_MODEL_DRAG_DROP_HPP
#define OMEGA_EDITOR_MODEL_DRAG_DROP_HPP

#include <omega/model/model_system.hpp>

#include <imgui.h>

#include <cstdint>
#include <cstring>
#include <optional>

namespace omega_editor::widgets
{

inline constexpr const char* model_payload_type = "OMEGA_MODEL";

struct ModelDragPayload
{
    uint32_t index;
    uint32_t generation;
};

inline bool is_dragging_model()
{
    const auto* payload = ImGui::GetDragDropPayload();

    return payload && payload->IsDataType(model_payload_type);
}

inline void begin_model_drag(omega::ModelHandle handle, const omega::LoadedModel& model)
{
    if (!handle.is_valid())
        return;

    if (!ImGui::BeginDragDropSource())
        return;

    const ModelDragPayload payload{handle.index, handle.generation};

    ImGui::SetDragDropPayload(model_payload_type, &payload, sizeof(payload));

    if (model.name.empty())
        ImGui::Text("Model %u", handle.index);
    else
        ImGui::TextUnformatted(model.name.c_str());

    ImGui::TextDisabled("%zu nodes | %zu meshes", model.nodes.size(), model.meshes.size());

    ImGui::EndDragDropSource();
}

// Called inside an existing BeginDragDropTarget block
inline std::optional<omega::ModelHandle> accept_model_payload(const omega::ModelSystem& models)
{
    const auto* payload = ImGui::GetDragDropPayload();

    if (!payload || !payload->IsDataType(model_payload_type) || payload->DataSize != sizeof(ModelDragPayload))
    {
        return std::nullopt;
    }

    ModelDragPayload data{};

    std::memcpy(&data, payload->Data, sizeof(data));

    const omega::ModelHandle handle{data.index, data.generation};

    if (!models.is_valid(handle))
        return std::nullopt;

    const auto* accepted = ImGui::AcceptDragDropPayload(model_payload_type);

    if (accepted && accepted->IsDelivery())
        return handle;

    return std::nullopt;
}

} // namespace omega_editor::widgets

#endif // OMEGA_EDITOR_MODEL_DRAG_DROP_HPP
