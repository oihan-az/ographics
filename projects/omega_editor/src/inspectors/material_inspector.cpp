#include <omega_editor/scene/scene_document.hpp>
#include <imgui_internal.h>
#include <omega_graphics/assets/graphics_asset_system.hpp>
#include <omega_editor/inspectors/material_inspector.hpp>

#include <omega_editor/material_editor/material_editor_registry.hpp>
#include <omega_editor/widgets/asset_inspection.hpp>

#include <imgui.h>

#include <algorithm>
#include <utility>

namespace omega_editor
{

void MaterialInspector::set_context(MaterialEditorContext context)
{
    m_context.emplace(std::move(context));
}

MaterialInspector::MaterialInspector(omega::GraphicsAssetSystem& materials, SceneDocument& document)
    : m_materials(materials), m_document(document)
{
}

void MaterialInspector::render(widgets::AssetBrowserKey selected)
{
    if (!m_context)
        return;

    const auto& context = *m_context;

    const MaterialEditor* editor = context.editors.find(selected);

    if (!editor || !editor->has(selected, m_materials))
    {
        ImGui::TextDisabled("Material no longer available");
        return;
    }

    ImGui::PushID(selected.type.name());
    ImGui::PushID(static_cast<int>(selected.index));
    ImGui::PushID(static_cast<int>(selected.generation));

    ImGui::Text("Material %u", selected.index);

    ImGui::TextDisabled("%s", editor->name.c_str());

    // Material preview
    if (context.material_thumbnail)
    {
        if (const auto thumbnail = context.material_thumbnail(selected))
        {
            ImGui::Spacing();

            const float available_width = ImGui::GetContentRegionAvail().x;

            const float preview_size = std::min(available_width, 256.0f);

            if (preview_size > 0.0f)
            {
                const float offset = (available_width - preview_size) * 0.5f;

                ImGui::SetCursorPosX(ImGui::GetCursorPosX() + offset);

                ImGui::Image(*thumbnail, ImVec2(preview_size, preview_size));
            }
        }
    }

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    // Defer navigation until material editing finishes
    std::optional<widgets::AssetBrowserKey> material_navigation;
    std::optional<omega::TextureHandle> texture_navigation;

    MaterialEditorContext ctx = context;

    ctx.select_material = [&](const widgets::AssetBrowserKey& key)
    {
        material_navigation = key;
    };

    ctx.select_texture = [&](omega::TextureHandle handle)
    {
        texture_navigation = handle;
    };

    std::function<bool(bool)> replay;
    if (editor->edit(selected, m_materials, ctx, replay))
    {
        m_document.record_applied_edit("Edit " + editor->name + " Material", std::move(replay),
                                       SceneDocument::HistoryIcon::Material, SceneDocument::HistoryScope::Asset,
                                       ImGui::GetActiveID());
    }

    ImGui::Spacing();

    widgets::inspect_asset(m_materials, omega::ErasedHandle{selected.type, selected.index, selected.generation}, false);

    ImGui::PopID();
    ImGui::PopID();
    ImGui::PopID();

    // Execute deferred navigation
    if (material_navigation && context.select_material)
        context.select_material(*material_navigation);

    if (texture_navigation && context.select_texture)
        context.select_texture(*texture_navigation);
}

} // namespace omega_editor
