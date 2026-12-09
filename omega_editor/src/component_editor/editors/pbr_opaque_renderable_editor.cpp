#include <omega_editor/component_editor/editors/pbr_opaque_renderable_editor.hpp>

#include <omega_editor/component_editor/component_editor_context.hpp>
#include <omega_editor/widgets/inspector.hpp>
#include <omega_editor/widgets/material_reference.hpp>

#include <imgui.h>

namespace
{

using namespace omega_editor::widgets;

template <typename T> void draw_handle(const T& handle)
{
    if (!handle.is_valid())
    {
        ImGui::TextDisabled("None");
        return;
    }

    ImGui::Text("%u", handle.index);
    ImGui::SetItemTooltip("Index: %u\nGeneration: %u", handle.index, handle.generation);
}

} // namespace

namespace omega_editor
{

bool edit_pbr_opaque_renderable(omega::PbrOpaqueRenderable& renderable, ComponentEditorContext& ctx)
{
    bool changed = false;

    if (ImGui::TreeNodeEx("Geometry", section_flags | ImGuiTreeNodeFlags_DefaultOpen))
    {
        if (begin_properties("GeometryProperties"))
        {
            property("Mesh");
            draw_handle(renderable.mesh);

            ImGui::EndTable();
        }

        ImGui::TreePop();
    }

    ImGui::Spacing();

    if (ImGui::TreeNodeEx("Material", section_flags | ImGuiTreeNodeFlags_DefaultOpen))
    {
        changed |= edit_material_reference("##Material", renderable.material, ctx.materials);

        ImGui::TreePop();
    }

    return changed;
}

} // namespace omega_editor