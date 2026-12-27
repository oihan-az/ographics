#include <omega_pbr_surface_editor/component_editor/editors/pbr_opaque_renderable_editor.hpp>

#include <omega_editor/component_editor/component_editor_context.hpp>
#include <omega_editor/widgets/inspector.hpp>
#include <omega_editor/widgets/material_reference.hpp>
#include <omega_editor/widgets/mesh_reference.hpp>

#include <omega_graphics/mesh/vertex.hpp>

#include <imgui.h>

namespace omega_editor
{

bool edit_pbr_opaque_renderable(omega::PbrOpaqueRenderable& renderable, ComponentEditorContext& ctx)
{
    using namespace widgets;

    bool changed = false;

    if (ImGui::TreeNodeEx("Geometry", section_flags | ImGuiTreeNodeFlags_DefaultOpen))
    {
        const auto layout = omega::standard_vertex_layout();

        changed |= edit_mesh_reference("##Mesh", renderable.mesh, ctx.meshes, &layout);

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
