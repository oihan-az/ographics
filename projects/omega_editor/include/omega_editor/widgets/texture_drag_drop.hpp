#include <omega_graphics/assets/graphics_asset_system.hpp>
#ifndef OMEGA_EDITOR_TEXTURE_DRAG_DROP_HPP
#define OMEGA_EDITOR_TEXTURE_DRAG_DROP_HPP

#include <imgui.h>

#include <cstring>
#include <optional>

namespace omega_editor::widgets
{

inline constexpr const char* texture_payload_type = "OMEGA_TEXTURE";

struct TextureDragPayload
{
    uint32_t index;
    uint32_t generation;
};

inline void begin_texture_drag(omega::TextureHandle handle)
{
    if (!handle.is_valid())
        return;

    if (!ImGui::BeginDragDropSource())
        return;

    const TextureDragPayload payload{handle.index, handle.generation};

    ImGui::SetDragDropPayload(texture_payload_type, &payload, sizeof(payload));

    ImGui::Text("Texture %u", handle.index);

    ImGui::EndDragDropSource();
}

inline bool is_material_texture_compatible(const omega::TextureMetadata& asset)
{
    if (asset.type != ogfx::ImageType::Image2D || asset.depth != 1 || asset.array_layers != 1)
    {
        return false;
    }

    switch (asset.format)
    {
    case ogfx::Format::Undefined:
    case ogfx::Format::D16_UNORM:
    case ogfx::Format::D24_UNORM_S8_UINT:
    case ogfx::Format::D32_FLOAT:
    case ogfx::Format::D32_FLOAT_S8_UINT:
        return false;

    default:
        return true;
    }
}

inline std::optional<omega::TextureHandle> accept_texture_drop(const omega::GraphicsAssetSystem& textures)
{
    if (!ImGui::BeginDragDropTarget())
        return std::nullopt;

    std::optional<omega::TextureHandle> result;

    const ImGuiPayload* payload = ImGui::GetDragDropPayload();

    if (payload && payload->IsDataType(texture_payload_type) && payload->DataSize == sizeof(TextureDragPayload))
    {
        TextureDragPayload data{};

        std::memcpy(&data, payload->Data, sizeof(data));

        const omega::TextureHandle handle{data.index, data.generation};

        const auto* texture = textures.metadata(handle);

        if (texture && is_material_texture_compatible(*texture))
        {
            const ImGuiPayload* accepted = ImGui::AcceptDragDropPayload(texture_payload_type);

            if (accepted && accepted->IsDelivery())
                result = handle;
        }
    }

    ImGui::EndDragDropTarget();

    return result;
}

} // namespace omega_editor::widgets

#endif // !defined(OMEGA_EDITOR_TEXTURE_DRAG_DROP_HPP)
