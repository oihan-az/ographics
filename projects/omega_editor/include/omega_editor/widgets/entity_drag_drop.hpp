#ifndef OMEGA_EDITOR_ENTITY_DRAG_DROP_HPP
#define OMEGA_EDITOR_ENTITY_DRAG_DROP_HPP

#include <omega_ecs/entity/entity.hpp>

#include <imgui.h>

#include <cstring>
#include <optional>

namespace omega_editor::widgets
{

inline constexpr char entity_payload_type[] = "ENTITY";

inline std::optional<omega::Entity> dragged_entity(const ImGuiPayload* payload)
{
    if (!payload || !payload->IsDataType(entity_payload_type) || payload->DataSize != sizeof(omega::Entity))
        return std::nullopt;

    omega::Entity entity;
    std::memcpy(&entity, payload->Data, sizeof(entity));
    return entity;
}

} // namespace omega_editor::widgets

#endif // OMEGA_EDITOR_ENTITY_DRAG_DROP_HPP
