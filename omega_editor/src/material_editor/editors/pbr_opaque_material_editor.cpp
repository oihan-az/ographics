#include <omega_editor/material_editor/editors/pbr_opaque_material_editor.hpp>
#include <omega_editor/material_editor/material_editor_context.hpp>
#include <omega_editor/widgets/material_reference.hpp>
#include <omega_editor/widgets/texture_reference.hpp>

#include <omega/material/materials/pbr_opaque_material.hpp>

#include <imgui.h>

namespace omega_editor
{

bool edit_pbr_opaque_material(omega::PbrOpaqueMaterial& material, MaterialEditorContext& ctx)
{
    bool changed = false;

    ImGui::SeparatorText("Base Material");

    changed |= widgets::edit_material_reference("Opaque Material", material.opaque_material, ctx);

    ImGui::SeparatorText("Surface");

    changed |= ImGui::SliderFloat("Metallic", &material.metallic_factor, 0.0f, 1.0f);

    changed |= ImGui::SliderFloat("Roughness", &material.roughness_factor, 0.0f, 1.0f);

    changed |= widgets::edit_texture_reference("Metallic Roughness Texture", material.metallic_roughness_texture, ctx);

    ImGui::SeparatorText("Normal");

    changed |= ImGui::DragFloat("Normal Scale", &material.normal_scale, 0.01f);

    changed |= widgets::edit_texture_reference("Normal Texture", material.normal_texture, ctx);

    ImGui::SeparatorText("Occlusion");

    changed |= ImGui::SliderFloat("Occlusion Strength", &material.occlusion_strength, 0.0f, 1.0f);

    changed |= widgets::edit_texture_reference("Occlusion Texture", material.occlusion_texture, ctx);

    ImGui::SeparatorText("Emissive");

    changed |= ImGui::ColorEdit3("Emissive Factor", &material.emissive_factor.x,
                                 ImGuiColorEditFlags_HDR | ImGuiColorEditFlags_Float);

    changed |= widgets::edit_texture_reference("Emissive Texture", material.emissive_texture, ctx);

    return changed;
}

} // namespace omega_editor